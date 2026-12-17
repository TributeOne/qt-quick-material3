// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its CupertinoDesktopTextSelectionToolbar
// (desktop_text_selection_toolbar.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): where it stands
// (widgets/desktop_text_selection_toolbar_layout_delegate.dart) and its fade (widgets/
// text_selection.dart).
// Copyright 2013 The Flutter Authors (cupertino_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The menu of a selection on macOS with Theme.StyleControls when no tool shows the system's
// (Theme.selectionMenu, decision 0024), which a secondary click opens at the pointer: the
// inside of TextSelectionHandles and not for apps. It lies where the handles would, in the
// window's overlay or the item of an open popup. Short references:
// desktop_text_selection_toolbar.dart.
//
// 222 wide, its buttons in a column inside a padding of 6, rounded by 8, with a border of 1 in
// 0xFFB8B8B8 or 0xFF5B5B5B and on 0xB2FFFFFF or 0xB2303030 by the brightness, with a shadow of
// ARGB(60, 0, 0, 0), a blur of 10, a spread of 0.5 and 4 down (:14-40). Its corner at its
// anchor, moved in where it would reach closer than 8 to the window's right or bottom edge
// (:12, :96-110; flutter: widgets/desktop_text_selection_toolbar_layout_delegate.dart:38-48).
// Values of the source; native; to be measured against NSTextView.
//
// Not ported: the blur and the saturation of what lies behind it (:15-16, :70-73), and the
// superellipse of its corners, which is a rounded rectangle here.
Item {
    id: root

    // Where the window is, and the pointer, in the parent's coordinates
    property rect bounds
    property point anchor
    // The texts of the buttons, in their order
    property list<string> labels
    // The selection is in view; else the menu fades out
    // (flutter: widgets/text_selection.dart:1588)
    property bool inView: true
    // The editor whose selection it is: a press on the menu is no press outside its field
    // (pressoutside.h)
    property Item selectionOf: null

    // The parts, for measurement and tests: the container
    readonly property Item containerItem: container

    // _kToolbarScreenPadding, _kToolbarWidth, _kToolbarBorderRadius, _kToolbarPadding (:12-20)
    readonly property real screenPadding: 8
    readonly property real toolbarWidth: 222
    readonly property real radius: 8
    readonly property real padding: 6
    readonly property rect inner: Qt.rect(root.bounds.x + root.screenPadding, root.bounds.y + root.screenPadding, Math.max(0, root.bounds.width - 2 * root.screenPadding), Math.max(0, root.bounds.height - 2 * root.screenPadding))

    signal triggered(int index)

    function buttonAt(index: int): CupertinoDesktopTextSelectionToolbarButton {
        return buttons.itemAt(index) as CupertinoDesktopTextSelectionToolbarButton;
    }

    x: root.inner.x + Math.min(root.anchor.x - root.inner.x, root.inner.width - root.width)
    y: root.inner.y + Math.min(root.anchor.y - root.inner.y, root.inner.height - root.height)
    width: root.toolbarWidth
    height: column.implicitHeight + 2 * root.padding
    // It fades in when it comes and out and in with the selection's place, in 150 ms, linearly
    // (flutter: widgets/text_selection.dart:1588, :1937-1960)
    opacity: 0

    Behavior on opacity {
        NumberAnimation {
            duration: 150
        }
    }

    Component.onCompleted: root.opacity = Qt.binding(() => root.inView ? 1 : 0)

    // The shadow (:21-28)
    ShaderEffect {
        id: shadow

        readonly property real margin: 30
        readonly property size itemSize: Qt.size(shadow.width, shadow.height)
        readonly property point shapeOrigin: Qt.point(shadow.margin, shadow.margin)
        readonly property size shapeSize: Qt.size(root.width, root.height)
        readonly property size radii: Qt.size(root.radius, root.radius)
        readonly property color shadowColor: Qt.rgba(0, 0, 0, 60 / 255)
        readonly property color borderColor: "transparent"
        // the sigma of the blur radius 10 (flutter 3.47.9: engine/src/flutter/lib/ui/
        // painting.dart:8712-8719)
        readonly property real shadowSigma: 10 * 0.57735 + 0.5
        readonly property real shadowSpread: 0.5
        readonly property real shadowOuter: 0
        readonly property real hasPicture: 0
        readonly property real borderWidth: 0
        readonly property Item picture: nothing

        x: -shadow.margin
        y: 4 - shadow.margin
        width: root.width + 2 * shadow.margin
        height: root.height + 2 * shadow.margin
        fragmentShader: "qrc:/qt/qml/Material3/textfield/cupertinoshape.frag.qsb"
    }

    // No picture for the shader
    Item {
        id: nothing

        width: 1
        height: 1
        visible: false
        layer.enabled: true
    }

    Rectangle {
        id: container

        anchors.fill: parent
        radius: root.radius
        color: root.Theme.dark ? "#b2303030" : "#b2ffffff"
        border.width: 1
        border.color: root.Theme.dark ? "#ff5b5b5b" : "#ffb8b8b8"
        antialiasing: true
    }

    Column {
        id: column

        x: root.padding
        y: root.padding
        width: root.width - 2 * root.padding

        Repeater {
            id: buttons

            model: root.labels.length

            CupertinoDesktopTextSelectionToolbarButton {
                id: button

                required property int index

                width: column.width
                text: root.labels[button.index] ?? ""

                onClicked: root.triggered(button.index)
            }
        }
    }
}
