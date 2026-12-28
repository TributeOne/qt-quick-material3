// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the options of its Autocomplete (autocomplete.dart), on
// its Material (material.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The list of options that an Autocomplete shows, not for apps: a Material at the elevation 4 with
// its options below each other, as high as they are and at most maxHeight, in which it scrolls
// (autocomplete.dart:246-257, 314-342).
//
// The surface is the Material's default: the theme's canvas color, which is the color scheme's
// surface, in a rectangle without rounded corners, with a shadow in the scheme's shadow color
// (material.dart:455, 460; theme_data.dart:548).
Item {
    id: root

    required property var options
    // The source's displayStringForOption
    required property var displayStringForOption
    required property int highlightedIndex
    // The source's optionsMaxHeight
    required property real maxHeight
    // The height there is for the list at its place
    required property real room

    // The parts, for measuring and tests
    readonly property Item containerItem: container
    readonly property alias listItem: list

    // set when the list is there: only what changes from then on is scrolled to
    property bool made: false

    signal selected(int index)

    function optionAt(index: int): AutocompleteOption {
        return list.itemAtIndex(index) as AutocompleteOption;
    }

    // The options have changed. The list stays where it is scrolled to, as far as it reaches still:
    // the source's keeps its ScrollController, where a view of Qt begins anew with a new model.
    // Laid out at once, since the place of the list follows from its height.
    function takeOptions(): void {
        const offset = list.contentY - list.originY;
        list.model = root.options.length;
        list.forceLayout();
        list.contentY = list.originY + Math.max(0, Math.min(offset, list.contentHeight - list.height));
    }

    // Scrollable.ensureVisible(alignment: 0.5), without a duration (autocomplete.dart:285-301)
    function showHighlight(): void {
        list.positionViewAtIndex(root.highlightedIndex, ListView.Center);
    }

    implicitHeight: Math.min(list.contentHeight, root.maxHeight)

    onOptionsChanged: {
        if (root.made)
            root.takeOptions();
    }
    onHighlightedIndexChanged: {
        if (root.made)
            root.showHighlight();
    }
    Component.onCompleted: {
        root.takeOptions();
        root.made = true;
    }

    // material.dart:915-920
    ElevationShadow {
        anchors.fill: container
        elevation: 4 // autocomplete.dart:247
        color: root.Theme.colorScheme.shadow // material.dart:460
    }

    Rectangle {
        id: container

        anchors.fill: parent
        color: root.Theme.colorScheme.surface // material.dart:455, theme_data.dart:548
    }

    // The viewport's clip. The list in it is as high as it can become and not as high as it is:
    // Qt makes the options that lie within its height only, so a list as high as its options would
    // begin without any. What reaches below the surface is cut off here, for the pointer too.
    Item {
        anchors.fill: parent
        clip: true

        ListView {
            id: list

            width: parent.width
            height: Math.max(0, Math.min(root.maxHeight, root.room))
            interactive: list.contentHeight > list.height
            // The options are gone through by the Autocomplete's keys
            keyNavigationEnabled: false
            currentIndex: -1
            // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter:
            // widgets/scroll_configuration.dart:243-257)
            boundsBehavior: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

            // A mouse does not drag (flutter: widgets/scroll_configuration.dart:29-38, 120)
            acceptedButtons: Qt.NoButton

            // MaterialScrollBehavior gives a vertical list a Scrollbar on the desktop
            // (app.dart:800-812)
            T.ScrollBar.vertical: ScrollBar {
                readonly property int platform: root.Theme.platform

                policy: platform === Theme.MacOS || platform === Theme.Linux || platform === Theme.Windows ? T.ScrollBar.AsNeeded : T.ScrollBar.AlwaysOff
            }

            delegate: AutocompleteOption {
                id: option

                required property int index

                width: ListView.view ? ListView.view.width : 0
                // while the options change there may be more rows than options for a moment
                text: option.index < root.options.length ? String(root.displayStringForOption(root.options[option.index])) : ""
                highlighted: option.index === root.highlightedIndex

                onClicked: root.selected(option.index)
            }
        }
    }
}
