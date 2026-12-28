// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): an option of its Autocomplete (autocomplete.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One option in the list of an Autocomplete, not for apps: the source's InkWell around a padding
// of 16 with the option's text, which wraps (autocomplete.dart:325-339). The option that the
// keyboard would take has the theme's focus color over it, under the text (:333).
//
// It never takes the focus, neither by a press nor by the Tab key: the field keeps it (the
// source's ExcludeFocus, flutter: widgets/autocomplete.dart:658).
T.AbstractButton {
    id: control

    property bool highlighted: false

    // The parts, for measuring and tests
    readonly property Item labelItem: control.contentItem
    readonly property Item highlightItem: highlight

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: implicitContentHeight + topPadding + bottomPadding

    padding: 16 // autocomplete.dart:334
    // The source's Material gives what lies on it bodyMedium, whatever the page has (material.dart:472)
    font: control.Theme.textTheme.bodyMedium.font
    focusPolicy: Qt.NoFocus

    // Semantics(button: true, selected: highlight), autocomplete.dart:322-324
    Accessible.selectable: true
    Accessible.selected: control.highlighted

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    // The ink in the theme's colors, as a bare InkWell has it
    background: ListTileSurface {
        control: control
        hovered: sensor.hovered
    }

    contentItem: Label {
        id: label

        // the option has the name; without this iOS is told of two elements
        Accessible.ignored: true
        text: control.text
        textFormat: Text.PlainText
        // the source's Text wraps unless it is told not to (flutter: widgets/text.dart:67)
        wrapMode: Text.Wrap
        // TextAlign.start, by the layout and not by the letters. Qt turns the side round itself
        // where the text inherits the mirroring.
        horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
    }

    // The Container's color, painted over the ink of the InkWell around it: the theme's focusColor
    // (theme_data.dart:563), black or white at 12 %
    Rectangle {
        id: highlight

        anchors.fill: parent
        z: -0.5
        visible: control.highlighted
        color: control.Theme.dark ? "#1fffffff" : "#1f000000"
    }
}
