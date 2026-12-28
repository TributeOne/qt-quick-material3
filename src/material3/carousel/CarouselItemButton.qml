// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the InkWell or the GestureDetector that its CarouselView
// puts around an item (carousel.dart:660-677).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What takes the taps on one item of a CarouselView that is seen. Not for apps. CarouselFlow makes
// it, places it over the item, or under it without enableSplash, gives it its ink and uses it
// again for the next item.
T.AbstractButton {
    id: control

    required property CarouselFlow flow
    // The item's place in the list, and what it says
    property int row: -1
    property string said

    // Whether a mouse is over the item, never a finger
    readonly property bool mouseHovered: sensor.hovered
    // The press as the ink shows it: a finger's tap competes with the scrolling
    readonly property alias tapDown: tapDown

    // The keyboard gives the focus, a tap does not, as an InkWell of the source; the
    // GestureDetector takes none
    focusPolicy: control.flow.enableSplash ? Qt.TabFocus : Qt.NoFocus

    // The source merges the item with its InkWell into one node that says all its texts
    Accessible.role: Accessible.Button
    Accessible.name: control.said

    // Space comes from the template
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()
    Keys.onPressed: event => {
        tapDown.notePress(event);
        event.accepted = control.flow.moveFocus(event.key, control);
    }
    // A word still being composed is in a text field's text before clicked()
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onClicked: control.flow.tapped(control.row)

    TapDown {
        id: tapDown

        control: control
    }

    HoverSensor {
        id: sensor

        enabled: control.flow.enableSplash
    }
}
