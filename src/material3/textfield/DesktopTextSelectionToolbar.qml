// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its menu of a selection for a pointer
// (desktop_text_selection_toolbar.dart), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): where it stands
// (widgets/desktop_text_selection_toolbar_layout_delegate.dart) and its fade
// (widgets/text_selection.dart).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The menu of a selection on Fuchsia, Linux, macOS and Windows with Theme.StyleControls, which a
// secondary click opens at the pointer and a finger at the middle of the selection's top: the
// inside of TextSelectionHandles and not for apps. It lies where the handles would, in the
// window's overlay or the item of an open popup.
//
// 222 wide, a column of its buttons on the theme's default Material color, rounded by 7, with
// the elevation 1 (desktop_text_selection_toolbar.dart:17, :49-60; the color of a card,
// material.dart:456, theme_data.dart:548). Its corner at its anchor, moved in where it would
// reach closer than 8 to the window's right or bottom edge (:16, :62-83; flutter:
// widgets/desktop_text_selection_toolbar_layout_delegate.dart:38-48).
//
// It is no Menu of the style: the source's is a widget of its own, with neither the menu's
// motion nor its keys.
Item {
    id: root

    // Where the window is, and the pointer, in the parent's coordinates
    property rect bounds
    property point anchor
    // The texts of the buttons, in their order
    property list<string> labels
    property bool mirrored: false
    // The buttons of a finger, as Fuchsia has them in this menu
    // (adaptive_text_selection_toolbar.dart:267-281, :329-332): at their own size in the middle
    // of the column (Column's CrossAxisAlignment.center, :80), with the toolbar's paddings
    property bool touchButtons: false
    // The selection is in view; else the menu fades out
    // (flutter: widgets/text_selection.dart:1588)
    property bool inView: true
    // The editor whose selection it is: a press on the menu is no press outside its field
    // (pressoutside.h)
    property Item selectionOf: null

    // The parts, for measurement and tests: the container (the Material), and the buttons
    readonly property Item containerItem: container

    // _kToolbarScreenPadding, _kToolbarWidth (:16-17)
    readonly property real screenPadding: 8
    readonly property real toolbarWidth: 222
    // :66-77, layout delegate :38-48
    readonly property rect inner: Qt.rect(root.bounds.x + root.screenPadding, root.bounds.y + root.screenPadding, Math.max(0, root.bounds.width - 2 * root.screenPadding), Math.max(0, root.bounds.height - 2 * root.screenPadding))

    signal triggered(int index)

    function buttonAt(index: int): TextSelectionToolbarButton {
        return buttons.itemAt(index) as TextSelectionToolbarButton;
    }

    x: root.inner.x + Math.min(root.anchor.x - root.inner.x, root.inner.width - root.width)
    y: root.inner.y + Math.min(root.anchor.y - root.inner.y, root.inner.height - root.height)
    width: root.toolbarWidth
    height: column.implicitHeight
    // It fades in when it comes and out and in with the selection's place, in 150 ms, linearly
    // (flutter: widgets/text_selection.dart:1588, :1937-1960)
    opacity: 0
    // the field's direction, for the buttons' labels
    LayoutMirroring.enabled: root.mirrored
    LayoutMirroring.childrenInherit: true

    Behavior on opacity {
        NumberAnimation {
            duration: 150
        }
    }

    Component.onCompleted: root.opacity = Qt.binding(() => root.inView ? 1 : 0)

    ElevationShadow {
        anchors.fill: parent
        radius: 7
        elevation: 1
        color: root.Theme.colorScheme.shadow
    }

    Rectangle {
        id: container

        anchors.fill: parent
        radius: 7
        color: root.Theme.colorScheme.surface
        antialiasing: true
    }

    Column {
        id: column

        width: root.width

        Repeater {
            id: buttons

            model: root.labels.length

            // The buttons span the menu's width (desktop_text_selection_toolbar_button.dart:60-61)
            TextSelectionToolbarButton {
                id: button

                required property int index

                desktop: !root.touchButtons
                position: button.index
                count: root.labels.length
                x: (column.width - button.width) / 2
                width: root.touchButtons ? button.implicitWidth : column.width
                text: root.labels[button.index] ?? ""
                // Clip.antiAlias of the container (:54): the first and the last are rounded where
                // they reach its corners
                topLeftRadius: button.index === 0 && !root.touchButtons ? 7 : 0
                topRightRadius: button.topLeftRadius
                bottomLeftRadius: button.index === root.labels.length - 1 && !root.touchButtons ? 7 : 0
                bottomRightRadius: button.bottomLeftRadius

                onClicked: root.triggered(button.index)
            }
        }
    }
}
