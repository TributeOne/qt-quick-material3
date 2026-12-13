// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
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

// The style's ScrollIndicator: the source's Scrollbar with interactive: false.
//
//     ListView {
//         ScrollIndicator.vertical: ScrollIndicator {}
//     }
//
// It comes with the first movement of the list, stays while active is true and goes some time
// after the last movement: 600 ms, then 300 ms of fading (iOS 1200 and 250). An app that moves
// the list itself need do nothing for that, but may write active for as long as it does. A list
// whose content fits shows nothing. Past an end of the list the thumb becomes shorter.
//
// The look is that of Theme.platform: 8 wide and 2 from the edge on the desktop, 4 at the edge
// on Android, 3 and 3 from the edge on iOS. It lies over the list and takes no room in it. It
// keeps out of the window's safe area where it lies under one.
//
// The source puts a Scrollbar beside a vertical list by itself on the desktop, and none on iOS
// and Android (app.dart:800-819). The style puts none anywhere: Qt attaches one where an app says
// so, on every platform.
//
// An app's own contentItem replaces the thumb: Qt gives it its place and size.
//
// Known differences from the source: its padding is all of the window's insets, wherever the
// bar is (scrollbar.dart:386), here it is the part that lies over the bar. Not ported: thickness,
// radius, scrollbarOrientation, notificationPredicate, the theme (ScrollbarTheme).
T.ScrollIndicator {
    id: control

    // null until it is first seen
    readonly property Item thumbItem: look.thumbItem

    implicitWidth: implicitBackgroundWidth + leftInset + rightInset
    implicitHeight: implicitBackgroundHeight + topInset + bottomInset

    background: ScrollbarLook {
        id: look

        bar: control
    }
}
