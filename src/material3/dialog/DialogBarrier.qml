// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the barrier of its showDialog (dialog.dart:1609)
// and of its showModalBottomSheet (bottom_sheet.dart:1259-1291), and from the Flutter
// framework (https://github.com/flutter/flutter): how a modal route fades its barrier
// (widgets/routes.dart), read at 3.41.7, not at the pinned 3.47.9.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T

// The scrim below a dialog or a bottom sheet of the style. Not for apps: what Dialog.qml
// and BottomSheet.qml set as their Overlay.modal and Overlay.modeless, with their
// barrierColor.
//
// Qt Quick Controls creates it below the dialog when the dialog is shown, as large as the
// window, sets its opacity to 1 then and to 0 when the dialog begins to close, and
// destroys it when the dialog is hidden. The fade is the answer to that.
//
// While the dialog closes the scrim is not found under the pointer (Item.containmentMask):
// a press, a release and the hover beside the dialog reach what lies below, as the
// source's barrier ignores pointers while its route runs backwards (flutter:
// widgets/routes.dart:2281-2284). Qt Quick Controls lets a modal popup keep the pointer
// from what is below only where its barrier contains it (found by test with Qt 6.11.3).
// The beginning of the closing is the moment Qt sets the opacity to 0, and an opening
// sets it back to 1.
//
// Known deviations from the source:
// - A fade that is turned around on its way begins anew from where it is and takes the
//   whole time again.
// - The wheel does not reach what lies below while the dialog closes: Qt Quick Controls
//   keeps it from there as long as the dialog is modal, whatever its barrier contains
//   (Qt 6.11.3, found by test).
Rectangle {
    id: root

    required property T.Popup dialog

    // The color of the scrim when the popup is fully open: the popup's barrierColor
    required property color barrierColor

    // Whether the popup drives the scrim itself, by share, instead of the fade of the
    // barrier's own. The bottom sheet does: its scrim follows the value of its route,
    // which a drag moves too (BottomSheet.qml).
    property bool driven: false

    // The share of the barrier color's opacity that is shown while driven
    property real share: 1

    containmentMask: fade.targetValue === 0 ? noPointer : null

    // A driven scrim shows its share of the color: the source's ColorTween from the color
    // without opacity to the color (bottom_sheet.dart:1264-1270)
    color: root.driven ? Qt.rgba(root.barrierColor.r, root.barrierColor.g, root.barrierColor.b, root.barrierColor.a * root.share) : root.barrierColor

    // A dialog: the source goes from the color without opacity to the color (flutter:
    // widgets/routes.dart:2303-2313), which is this opacity, in the time of the route,
    // 150 ms (dialog.dart:1843), along barrierCurve, ease, Cubic(0.25, 0.1, 0.25, 1.0)
    // (flutter: widgets/routes.dart:1872, animation/curves.dart:1513). On the way out
    // the source applies the same curve to a value that runs from 1 to 0, which for an
    // animation from 1 to 0 is the curve turned about its middle,
    // Cubic(1 - 0.25, 1 - 1.0, 1 - 0.25, 1 - 0.1).
    QtObject {
        id: noPointer

        function contains(point: point): bool {
            return false;
        }
    }

    // A driven scrim keeps the opacity 1 until the popup is hidden: the Behavior takes Qt
    // Quick Controls' write of 0 at the beginning of the closing (and records it in
    // targetValue, which the containment mask reads) and animates to 1 at once
    Behavior on opacity {
        id: fade

        NumberAnimation {
            to: root.driven ? 1 : fade.targetValue
            duration: root.driven ? 0 : 150
            easing.type: Easing.BezierSpline
            easing.bezierCurve: fade.targetValue === 0 ? [0.75, 0.0, 0.75, 0.9, 1, 1] : [0.25, 0.1, 0.25, 1.0, 1, 1]
        }
    }
}
