// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Scrollbar (scrollbar.dart), which on iOS is the
// CupertinoScrollbar of the package cupertino_ui 1.1.8 (same repository: scrollbar.dart), on
// the framework's RawScrollbar (Flutter 3.47.9, https://github.com/flutter/flutter:
// widgets/scrollbar.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's ScrollBar: the source's Scrollbar.
//
//     ListView {
//         ScrollBar.vertical: ScrollBar {}
//     }
//
// It is seen as a ScrollIndicator is (ScrollIndicator.qml), and is taken by its thumb with a
// mouse or a finger. On the desktop the thumb has colors for a mouse that is over it and for
// one that drags it, and a press beside it scrolls by a page, in 100 ms. On iOS the thumb
// becomes thicker in 100 ms when it is taken, and a press beside it does nothing. On Android it
// is not interactive unless the app says so, as in the source (scrollbar.dart:242-244).
//
// policy: ScrollBar.AsNeeded, the default, is the source's thumbVisibility: false, and
// ScrollBar.AlwaysOn is true, for a list whose content does not fit; ScrollBar.AlwaysOff shows
// nothing. trackVisibility gives a bar that is always there its track, where a mouse makes the
// thumb 12 wide; iOS has none.
//
// A bar that is not seen takes no press: what lies below gets it. A mouse that comes near its
// place brings it back. While it is seen it takes what is pressed on its track, and a finger
// takes the thumb in 48 by 48 around its middle: there the row below keeps a tap, and the
// thumb gets the finger when it moves along the bar.
//
// While the thumb is dragged the list is where the thumb says, whoever else writes its
// contentY, also when the list is not interactive: see scrollbarinput.h.
//
// size, position, active, orientation, stepSize, snapMode, increase() and decrease() are Qt's.
// On iOS and Android assistive technology is told nothing of the bar, as in the source: a screen
// reader would stop at it beside every list. An app that wants it there sets Accessible.ignored
// to false. On the desktop it finds the bar, its value and its steps whether the bar is seen or
// not, also before it was seen for the first time: only what is drawn fades, never the control.
// Not with ScrollBar.AlwaysOff. The value is Qt's, 0 to 100, and setting it scrolls the list.
//
// minimumSize does nothing here: the source's least length is in pixels, 48 (iOS 36). Where an
// app gives the bar its own contentItem, that item and the presses are Qt's.
//
// Known differences from the source: those of ScrollIndicator; no tick of the phone when the
// thumb is taken on iOS, which has no public way in Qt; the thumb stops at the ends there and
// does not go on when it is let go, where the source drags the list past its end and flings it
// (flutter: widgets/scrollbar.dart:1686-1700, 1818-1835); interactive: false holds on iOS too.
// The buttons of Qt's ScrollBar (increase.indicator, decrease.indicator) take no presses.
T.ScrollBar {
    id: control

    // Scrollbar.trackVisibility (scrollbar.dart:151)
    property bool trackVisibility: false

    // null until they are first seen
    readonly property Item thumbItem: look.thumbItem
    readonly property Item trackItem: look.trackItem

    // not on a phone, see above
    Accessible.ignored: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.Android

    implicitWidth: implicitBackgroundWidth + leftInset + rightInset
    implicitHeight: implicitBackgroundHeight + topInset + bottomInset
    // its own hover would keep that of the rows from them, also while the bar is not seen
    hoverEnabled: false
    interactive: control.Theme.platform !== Theme.Android
    visible: control.policy !== T.ScrollBar.AlwaysOff

    background: ScrollbarLook {
        id: look

        bar: control
        trackVisibility: control.trackVisibility
        pointerHovers: sensor.hovered
        pointerPlace: sensor.point.position
    }

    // a mouse near the bar, which may lie over rows: on what the bar lies in, so that they keep
    // their hover
    HoverSensor {
        id: sensor

        target: control.parent
        enabled: control.interactive && control.policy !== T.ScrollBar.AlwaysOff
    }
}
