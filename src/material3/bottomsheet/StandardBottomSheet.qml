// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the persistent bottom sheet of its Scaffold,
// Scaffold.bottomSheet (scaffold.dart:2522-2577, 2615-2746), with the Scaffold's layout of
// it (scaffold.dart:1250-1269, 3253-3274), _StandardBottomSheet (scaffold.dart:3500-3653),
// BottomSheet (bottom_sheet.dart:375-459) and the Material 3 defaults
// (generated/bottom_sheet_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A standard bottom sheet: what the source shows as Scaffold.bottomSheet, a surface that
// stands at the bottom of the page while the page behind it stays usable. Named after the
// source's _StandardBottomSheet, of which it is the persistent case.
//
//     Page {
//         ListView {
//             anchors.fill: parent
//         }
//
//         StandardBottomSheet {
//             id: sheet
//
//             anchors.fill: parent
//
//             DraggableScrollableSheet {
//                 id: draggable
//
//                 expand: false
//                 initialChildSize: 0.1
//                 minChildSize: 0.1
//                 snap: true
//
//                 ListTile {
//                     width: draggable.availableWidth
//                     title: qsTr("Now playing")
//                 }
//             }
//         }
//     }
//
// It is an item of its page and no popup: it lies in the page, above what the page declares
// before it, below the page's popups and clipped by what clips the page (as the standard
// SideSheet does). The content is the sheet's children; the sheet gives it its width as
// availableWidth and its height as availableHeight.
//
// Properties:
// - backgroundColor: the surface, by default surfaceContainerLow. The source's Scaffold
//   passes none for its bottomSheet (scaffold.dart:2559-2575): the color is that of the
//   theme's BottomSheetThemeData, for which this property stands (bottom_sheet.dart:383-384).
// - maxWidth: the largest width of the surface, by default 640; Infinity for a surface as
//   wide as the room. It is the maxWidth of the source's constraints, which are those of
//   the theme's BottomSheetThemeData for the Scaffold's bottomSheet too, and the defaults'
//   BoxConstraints(maxWidth: 640) without them (scaffold.dart:3610-3611,
//   bottom_sheet.dart:381-382, bottom_sheet_theme.dart:109,
//   bottom_sheet_defaults_m3.g.dart:18). One below 0 or one that is no number, which the
//   source asserts against (flutter: widgets/basic.dart:2879-2880, rendering/box.dart:
//   560-581, 600-602), gives a surface without a width.
// - radius: the radius of the surface's upper corners, by default 28; 0 for square corners.
//   The lower corners are square. It stands for the source's shape, which is that of the
//   theme's BottomSheetThemeData for the Scaffold's bottomSheet, and the defaults' rounded
//   rectangle with the upper corners 28 without one (scaffold.dart:2559-2575, 3642,
//   bottom_sheet.dart:390, 423, bottom_sheet_theme.dart:86-90,
//   bottom_sheet_defaults_m3.g.dart:15-17).
//
// Place and size. The room is the sheet's own box, which the page gives it: in the source
// what lies between the app bar and the bars at the bottom, the body's room
// (scaffold.dart:1250-1257). The surface is as wide as the room, at most maxWidth, in its
// middle (bottom_sheet.dart:442-448), and its bottom is the room's
// (scaffold.dart:1258-1261). It is as high as its content asks for, implicitHeight, and no
// higher than the room (scaffold.dart:1221-1222, 1254). The content lies in a box as wide
// as the surface and as high as the room, from the surface's top: the constraints the
// source gives it. A DraggableScrollableSheet without expand takes that box's height as its
// room and asks for its size of it, so the surface is as high as the sheet inside is at the
// moment; with expand it would ask for the whole room at every size
// (DraggableScrollableSheet.qml). A Flickable as the content gives the height it wants as
// its implicitHeight and scrolls in availableHeight.
//
// The surface (background) is the modal sheet's (BottomSheetSurface): backgroundColor, the
// upper corners radius and the lower ones square, no shadow and no tint
// (bottom_sheet_defaults_m3.g.dart:13-17, 25-31). It does not clip its content
// (bottom_sheet.dart:391, Clip.none), so nothing follows the corners but the surface:
// content that reaches into a rounded corner is seen there. A Label in it has bodyMedium,
// the Material's text style (material.dart:472), as everywhere in the style.
//
// The pointer. Only the surface takes it: what lies in the room beside the surface and
// above it is the page's, as the Scaffold's body is. The surface takes every press, the
// wheel and the hover of a mouse that what is on it does not, so that none of them reaches
// the page under it: the source's Material takes every hit in its box (material.dart:486,
// 613), and the Scaffold's layout asks nothing below the first of its children that is hit
// (scaffold.dart:3432; flutter: rendering/custom_layout.dart:426-428, rendering/box.dart:
// 3359-3378).
//
// What the source's persistent sheet does not do is not here either:
// - It has no drag handle. The Scaffold passes no showDragHandle and no enableDrag for its
//   bottomSheet, enableDrag is then false (scaffold.dart:2701, "enableDrag ?? !isPersistent"),
//   and without enableDrag the theme's showDragHandle does not count
//   (bottom_sheet.dart:392-393). An app draws a handle of its own into the content, where a
//   drag on it moves a DraggableScrollableSheet.
// - It is not dragged away and it does not close: no gesture detector without enableDrag
//   (bottom_sheet.dart:450-458), and no close() (scaffold.dart:2524-2526, 3594-3599).
// - It does not slide in: its controller stands at 1.0 from the beginning
//   (scaffold.dart:2527-2528).
//
// A DraggableScrollableSheet as the content is reset when it is back at its initial size
// after it was above it: it counts as unchanged again and follows a new initialChildSize
// (DraggableScrollableSheet.reset()). The reset runs while the sheet tells its size, as in
// the source, so a sheet that comes back a rounding beside its initial size stands on it.
// The source's Scaffold does this through the entry it puts into the route's history while
// the sheet is above its initial size, and which it removes when the sheet is back
// (persistentBottomSheetExtentChanged, scaffold.dart:2529-2546, 2561-2563).
//
// For assistive technology the sheet is nothing of its own: in the source it is a container
// without a name and, as a persistent sheet, without an action (scaffold.dart:3622-3624,
// onDismiss is null). What the app puts into it is read.
//
// For measuring and tests, read-only: background is the surface where it is at the moment.
//
// Known deviations from the source:
// - The source's sheet is as wide as its content, at most 640; content that fills the
//   width, as a ListTile or a ListView does, makes it as wide as the room. Here the sheet
//   is as wide as the room, at most maxWidth, whatever the content (as BottomSheet).
// - The source builds Scaffold.bottomSheet into the Scaffold's own layout; here the page
//   gives the sheet its room, with anchors or a size.
// - The Scaffold hears a DraggableScrollableSheet anywhere below its bottomSheet
//   (scaffold.dart:2561-2562); here only one that is a child of the sheet itself.
// - Not ported: showBottomSheet, the sheet that slides in and is dragged away
//   (scaffold.dart:2837-2882), and with it enableDrag, showDragHandle, close() and the
//   animation; the scrim over the body and the floating action button that shrinks once a
//   DraggableScrollableSheet covers more than 70 % of the room
//   (_kBottomSheetDominatesPercentage, scaffold.dart:61, 3581-3593); "back", which resets
//   such a sheet to its initial size through the entry in the route's history
//   (scaffold.dart:2531-2541); the
//   keyboard's inset, behind which the source extends the surface while it lifts the content
//   (scaffold.dart:1188-1195, 3605-3647); of the constraints all but maxWidth (minWidth
//   and the heights), shape other than the radius of the upper corners, elevation and
//   clipBehavior (scaffold.dart:3511-3514).
Item {
    id: control

    // bottom_sheet_defaults_m3.g.dart:25, bottom_sheet.dart:383-384
    property color backgroundColor: control.Theme.colorScheme.surfaceContainerLow
    // constraints.maxWidth (bottom_sheet.dart:381-382, bottom_sheet_defaults_m3.g.dart:18)
    property real maxWidth: BottomSheetMotion.maxWidth
    // shape (bottom_sheet.dart:390, bottom_sheet_defaults_m3.g.dart:15-17)
    property real radius: Shapes.extraLargeTop
    default property alias contentData: contentBox.data

    readonly property real availableWidth: surface.width
    readonly property real availableHeight: surface.height
    // The part, for measuring and tests
    readonly property Item background: surface

    // The Material (bottom_sheet.dart:417-424), in the middle and at the bottom of the room
    // (Alignment.bottomCenter, bottom_sheet.dart:442-448, scaffold.dart:1258-1261)
    BottomSheetSurface {
        id: surface

        // The DraggableScrollableSheet among the children, whose size the Scaffold hears
        // (scaffold.dart:2561-2562)
        readonly property DraggableScrollableSheet draggable: {
            for (const child of contentBox.children) {
                const sheet = child as DraggableScrollableSheet;
                if (sheet)
                    return sheet;
            }
            return null;
        }
        // _persistentSheetHistoryEntry (scaffold.dart:2520): the sheet is above its initial
        // size
        property bool raised: false

        // What the content asks for: the highest implicitHeight among the children
        readonly property real implicitContentHeight: {
            let height = 0;
            for (const child of contentBox.children)
                height = Math.max(height, child.implicitHeight);
            return height;
        }

        x: (control.width - surface.width) / 2
        y: control.height - surface.height
        // constraints (bottom_sheet.dart:381-382, 442-448) within the room's width
        // (scaffold.dart:1253). Never below 0, and 0 for a maxWidth that is no number,
        // which Math.max() would hand on and the item would not take, keeping the width it
        // had.
        width: isNaN(control.maxWidth) ? 0 : Math.max(0, Math.min(control.maxWidth, control.width))
        // scaffold.dart:1254
        height: Math.max(0, Math.min(control.height, surface.implicitContentHeight))
        color: control.backgroundColor
        // shape (bottom_sheet.dart:423): BorderRadius.vertical(top:)
        // (bottom_sheet_defaults_m3.g.dart:16)
        topLeftRadius: control.radius
        topRightRadius: control.radius

        // persistentBottomSheetExtentChanged (scaffold.dart:2529-2546) with
        // precisionErrorTolerance (flutter: foundation/constants.dart:71). Removing the
        // history entry runs its onRemove, which resets the sheet (scaffold.dart:2533-2534,
        // 2543-2544; flutter: widgets/routes.dart:902-911).
        Connections {
            target: surface.draggable

            function onSizeChanged() {
                if (surface.draggable.size - surface.draggable.initialChildSize > 1e-10) {
                    surface.raised = true;
                } else if (surface.raised) {
                    surface.raised = false;
                    surface.draggable.reset();
                }
            }
        }

        // The surface takes every press, the wheel and the hover of a mouse that what is on
        // it does not (see above); as the standard SideSheet's
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
            // a MouseArea lets the wheel through unless it is told to take it
            onWheel: wheel => wheel.accepted = true
        }

        // The constraints of the content: as wide as the surface, and the room's height
        // from the surface's top (scaffold.dart:1252-1257), whatever the surface's height is
        // at the moment, so that content which takes its height from its room, as a
        // DraggableScrollableSheet does, does not take it from the surface it sizes
        Item {
            id: contentBox

            width: surface.width
            height: control.height
        }
    }
}
