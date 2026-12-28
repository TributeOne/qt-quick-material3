// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the InkWell around the header of a panel of its
// ExpansionPanelList (expansion_panel.dart:450-459, ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What takes the taps on the header of an ExpansionPanel with canTapOnHeader, below everything
// that the header shows. Not for apps.
//
// Its states have the colors of an InkWell that is given none, those of the theme, as a ListTile
// has them (ListTileBackground); the press has the panel's highlightColor and splashColor where
// the app has set them.
T.AbstractButton {
    id: root

    required property ExpansionPanelFrame panel

    // The keyboard gives the focus, a tap does not, as with every InkWell of the source: it can
    // have the focus (ink_well.dart:1397-1398) and asks for none in a tap (ink_well.dart:1273-1283)
    focusPolicy: Qt.TabFocus

    Accessible.role: Accessible.Button

    // flutter: widgets/app.dart:1265-1267, 1346-1348
    Keys.onReturnPressed: root.click()
    Keys.onEnterPressed: root.click()
    // a word still being composed is in a text field's text before the panel turns
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onClicked: root.panel.press()

    HoverSensor {
        id: sensor
    }

    // The ink comes with the first hover, focus or press
    background: ListTileSurface {
        id: surface

        control: root
        hovered: sensor.hovered
    }

    Binding {
        property: "highlightColor"
        target: surface.ink
        value: root.panel.highlightColor
        when: surface.ink !== null && root.panel.hasHighlightColor
    }

    Binding {
        property: "splashColor"
        target: surface.ink
        value: root.panel.splashColor
        when: surface.ink !== null && root.panel.hasSplashColor
    }
}
