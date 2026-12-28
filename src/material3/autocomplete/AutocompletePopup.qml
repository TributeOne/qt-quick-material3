// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the overlay
// child of its RawAutocomplete (widgets/autocomplete.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The place over the page in which an Autocomplete shows its options, not for apps: as wide as the
// Autocomplete, at whose top left corner its parent lies, and as high as what it holds, within the room there is (raw:
// 622-658). It never has the focus, and only the Autocomplete opens and closes it.
T.Popup {
    id: popup

    // The text field the options belong to
    required property T.TextField field
    // What shows the options
    required property Component view
    // The height there is
    required property real room
    // The edge at which it begins, from the parent's top, and whether it grows upwards from there
    required property real edge
    required property bool opensUp
    // Whether what lies in it is mirrored: an item in the overlay inherits nothing of the page
    required property bool turned

    // Whether a press is on what lies in it, until everything has heard of its end
    property bool pressed: false

    readonly property AutocompleteOptions list: loader.item as AutocompleteOptions
    readonly property Item shownItem: popup.list !== null ? popup.list.containerItem : loader.item as Item

    function letGo(): void {
        popup.pressed = press.active;
    }

    popupType: T.Popup.Item // docs/decisions/0010
    modal: false
    dim: false
    focus: false
    // The field's focus, its keys and a selection close it
    closePolicy: T.Popup.NoAutoClose
    y: popup.edge - (popup.opensUp ? popup.height : 0)
    height: Math.min(loader.implicitHeight, popup.room)
    padding: 0

    // The popup's own item is nothing for assistive technology (Tooltip.qml, hideFrame()): Qt gives
    // it the role of a dialog, and iOS tells VoiceOver of a new screen when one appears
    Component.onCompleted: {
        const frame = popup.contentItem.parent;
        frame.Accessible.role = Accessible.ToolTip;
        frame.Accessible.ignored = true;
    }

    contentItem: Item {
        // A press here is none outside the field, by which it would lose the focus (pressoutside.h):
        // the source's TextFieldTapRegion (raw:648)
        readonly property Item selectionOf: popup.field

        LayoutMirroring.enabled: popup.turned
        LayoutMirroring.childrenInherit: true

        // A list for every showing, which begins at its start: the source's is a new one too
        Loader {
            id: loader

            anchors.fill: parent
            active: popup.visible
            sourceComponent: popup.view
        }

        // Over the options, so that it hears of a press before them; it takes nothing away
        Item {
            anchors.fill: parent
            z: 1

            PointHandler {
                id: press

                onActiveChanged: {
                    if (press.active)
                        popup.pressed = true;
                    else
                        Qt.callLater(popup.letGo);
                }
            }
        }
    }
}
