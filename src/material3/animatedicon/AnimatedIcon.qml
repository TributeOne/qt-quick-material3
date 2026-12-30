// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its AnimatedIcon (animated_icons/animated_icons.dart)
// with the default color of its ThemeData.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// An icon that turns into another one: at the progress 0 it is the first, at 1 the second, and
// between them what the source draws there.
//
//     AnimatedIcon {
//         icon: AnimatedIcons.PlayPause
//         progress: player.playing ? 1 : 0
//
//         Behavior on progress {
//             NumberAnimation { duration: 200 }
//         }
//     }
//
// It moves nothing by itself: as in the source, whose progress is an Animation that the app
// drives, the time and the curve are the app's, and the source recommends none. While the
// progress stands still nothing is drawn anew.
//
// With Theme.iconSet: Theme.MaterialSymbolsRounded its corners are round and its ends the glyphs
// of that set (decision 0038).
//
// It is drawn in a square of size by size and takes no input. In an IconButton it is the
// animatedIcon, which gives it the button's color and icon size (IconButton.qml).
//
// For assistive technology it is nothing unless it gets a name, as with the source's
// semanticLabel (animated_icons.dart:84-93, 119): set Accessible.name, and a role, on it.
//
// An icon consists of several paths, each drawn over the one before, as the source does
// (animated_icons.dart:169-171). Where two lie over each other a translucent color shows
// twice, there as here.
Item {
    id: root

    // The icon, a value of AnimatedIcons (animated_icons.dart:81-82)
    required property int icon
    // Which moment is drawn; kept within 0 and 1 (animated_icons.dart:50-55)
    required property real progress

    // The icon theme around the source's icon: that of the Icon whose place it has in an
    // IconButton, null elsewhere
    readonly property Icon themeIcon: root.parent as Icon

    // The side of the square (animated_icons.dart:74-79). Without an icon theme
    // IconThemeData.fallback (flutter: widgets/icon_theme_data.dart:52), as in Icon.qml
    property real size: root.themeIcon !== null ? root.themeIcon.size : 24

    // animated_icons.dart:57-72, 114; without an icon theme ThemeData.iconTheme
    // (theme_data.dart:622-624, constants.dart:63, 69), as in Icon.qml
    property color color: root.themeIcon !== null ? root.themeIcon.color : root.Theme.dark ? "#ffffffff" : "#dd000000"

    // Whether the icon is made, and the ids and the bindings of the file it is in are there.
    // An IconButton waits for it. Not for apps.
    property bool completed: false

    // animated_icons.dart:121
    implicitWidth: root.size
    implicitHeight: root.size

    Component.onCompleted: root.completed = true

    Repeater {
        model: frame.paths.length

        Shape {
            id: shape

            // Both lists end before the shapes go where the icon becomes one that there is not:
            // hence the values for no path below
            required property int index
            // color.withOpacity(color.opacity * opacity) (animated_icons.dart:206)
            readonly property real pathOpacity: frame.opacities[shape.index] ?? 0

            width: root.size
            height: root.size
            // The renderer that draws curves as curves, with antialiased edges
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: Qt.rgba(root.color.r, root.color.g, root.color.b, root.color.a * shape.pathOpacity)
                // Path.fillType, whose default is PathFillType.nonZero (flutter 3.47.9:
                // engine/src/flutter/lib/ui/painting.dart:2785)
                fillRule: ShapePath.WindingFill
                strokeColor: "transparent"
                strokeWidth: -1

                PathSvg {
                    path: frame.paths[shape.index] ?? ""
                }
            }
        }
    }

    AnimatedIconFrame {
        id: frame

        icon: root.icon
        progress: root.progress
        size: root.size
        rightToLeft: root.LayoutMirroring.enabled
        rounded: root.Theme.iconSet === Theme.MaterialSymbolsRounded
    }
}
