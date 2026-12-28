// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Stepper (stepper.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The default controls of a step, Continue and Cancel (stepper.dart:627-703, referred to as S).
// Not for apps.
//
// The buttons keep their Material 3 form with either level of the theme (S:646-650).
Item {
    id: root

    property bool continueEnabled: true
    property bool cancelEnabled: true

    readonly property TextButton continueItem: continueButton
    readonly property TextButton cancelItem: cancelButton

    readonly property bool mirrored: root.LayoutMirroring.enabled

    signal continued
    signal canceled

    // A button with the shape and the padding of the controls (S:636-639)
    component ControlButton: TextButton {
        id: button

        // the density is added to a padding, and takes none off its sides
        // (button_style_button.dart:529-533)
        readonly property point density: button.Theme.visualDensity.baseSizeAdjustment

        Theme.styleVariant: Theme.Material3
        leftPadding: 16 + Math.max(0, button.density.x)
        rightPadding: 16 + Math.max(0, button.density.x)
        topPadding: Math.max(0, button.density.y)
        bottomPadding: Math.max(0, button.density.y)
        y: 16 + (48 - height) / 2

        // not a delegate of its own: the container's corners are an app's to set
        // (ButtonContainer.qml)
        Component.onCompleted: (button.background as ButtonContainer).radius = 2
    }

    implicitWidth: continueButton.width + 8 + cancelButton.width
    implicitHeight: 16 + 48 // S:642-644

    ControlButton {
        id: continueButton

        x: root.mirrored ? root.width - width : 0
        text: qsTr("Continue") // material_localizations.dart:1194
        enabled: root.continueEnabled
        // S:660-673
        foregroundColor: root.Theme.dark ? root.Theme.colorScheme.onSurface : root.Theme.colorScheme.onPrimary
        backgroundColor: root.Theme.dark ? "#00000000" : root.Theme.colorScheme.primary
        disabledBackgroundColor: "#00000000"
        // The style has none, so it is the default's (text_button_defaults_m3.g.dart:39-51)
        overlayColor: root.Theme.colorScheme.primary
        onClicked: root.continued()
    }

    ControlButton {
        id: cancelButton

        x: root.mirrored ? continueButton.x - 8 - width : continueButton.width + 8 // S:684
        text: qsTr("Cancel") // material_localizations.dart:1188
        enabled: root.cancelEnabled
        // Colors.white70 and Colors.black54 (S:627-630; colors.dart:421, 335)
        foregroundColor: root.Theme.dark ? "#b3ffffff" : "#8a000000"
        onClicked: root.canceled()
    }
}
