// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the Material of its BottomSheet
// (bottom_sheet.dart:375-459) with the _DragHandle (bottom_sheet.dart:465-518) and the
// Material 3 defaults (generated/bottom_sheet_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The surface of a bottom sheet: the inside of BottomSheet and StandardBottomSheet, and not
// an interface for apps; it may change with them at any time.
//
// What BottomSheet.build() gives its Material (bottom_sheet.dart:417-424): the color, by
// default surfaceContainerLow, the upper corners 28 and the lower ones square, no shadow
// and no tint (bottom_sheet_defaults_m3.g.dart:13-17, 25-31: the elevation 1 has a
// transparent shadow color and a transparent tint). With showDragHandle the drag handle
// lies at its top in the middle: a bar of 32 x 4 with round ends in onSurfaceVariant, in
// the middle of a box of 48 x 48 (bottom_sheet.dart:430, 495-512,
// bottom_sheet_defaults_m3.g.dart:37-40). For assistive technology the handle is a button
// with the name the sheet gives it (dragHandleName: the text stays in the sheet's file,
// where an app's translation finds it, docs/decisions/0018), whose press action asks for
// the sheet to be dismissed (dismissRequested, bottom_sheet.dart:487-494); a pointer tap on
// it does nothing.
//
// What a sheet puts into the surface lies above the handle's box.
Rectangle {
    id: surface

    // bottom_sheet.dart:392-393
    property bool showDragHandle: false
    // The label of the drag handle's Semantics (bottom_sheet.dart:491)
    property string dragHandleName

    // The bar of the drag handle, null without one
    readonly property Item dragHandleItem: surface.showDragHandle ? handleBar : null

    // onSemanticsTap of the drag handle (bottom_sheet.dart:398, 494)
    signal dismissRequested

    // Whether a point of the surface is in the drag handle's box
    function inHandle(x: real, y: real): bool {
        return surface.showDragHandle && x >= handleBox.x && x < handleBox.x + handleBox.width && y >= handleBox.y && y < handleBox.y + handleBox.height;
    }

    // bottom_sheet_defaults_m3.g.dart:15-17
    topLeftRadius: 28
    topRightRadius: 28
    bottomLeftRadius: 0
    bottomRightRadius: 0
    // bottom_sheet_defaults_m3.g.dart:25
    color: surface.Theme.colorScheme.surfaceContainerLow

    // The drag handle's box: kMinInteractiveDimension square (bottom_sheet.dart:495-498),
    // at the top in the middle (Alignment.topCenter, bottom_sheet.dart:430)
    Item {
        id: handleBox

        x: (parent.width - width) / 2
        y: 0
        width: Math.max(handleBar.width, Theme.minInteractiveDimension)
        height: Math.max(handleBar.height, Theme.minInteractiveDimension)
        visible: surface.showDragHandle

        Accessible.role: Accessible.Button
        Accessible.name: surface.dragHandleName
        Accessible.onPressAction: surface.dismissRequested()

        Rectangle {
            id: handleBar

            x: (parent.width - width) / 2
            y: (parent.height - height) / 2
            // dragHandleSize (bottom_sheet_defaults_m3.g.dart:40)
            width: 32
            height: 4
            radius: height / 2 // bottom_sheet.dart:503
            // dragHandleColor (bottom_sheet_defaults_m3.g.dart:37), at full opacity
            color: surface.Theme.colorScheme.onSurfaceVariant
        }
    }
}
