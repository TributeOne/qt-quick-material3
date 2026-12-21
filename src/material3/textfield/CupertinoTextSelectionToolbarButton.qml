// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its CupertinoTextSelectionToolbarButton
// (text_selection_toolbar_button.dart), the CupertinoButton it is (button.dart, constants.dart)
// and the chevrons of the toolbar's pages (text_selection_toolbar.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// A button of CupertinoTextSelectionToolbar: the inside of the style's selection on iOS and not
// for apps. Short references: text_selection_toolbar_button.dart unless named otherwise.
//
// A text of 15 with a letter spacing of -0.15 and weight 400, in no family of the theme
// (inherit: false, :11-16; the theme's family stands for the system's, see
// TextSelectionToolbarButton.qml), black or white by the brightness (:17-20), padded by 16 at the sides
// and 18 above and below (:26), at least 44 by 44 (CupertinoButton's large size, constants.dart:
// 84-88). Pressed, it is filled with ARGB(0x10) black or white (:21-24), rounded by 12
// (constants.dart:74-78), and does nothing else (pressedOpacity 1, :76-88); the release on it
// triggers it (:62-70). A chevron instead of the text (chevron: -1 back, 1 next) is 10 square,
// stroked 2 wide with round ends (text_selection_toolbar.dart:30-31, the chevron painter).
T.AbstractButton {
    id: control

    property int chevron: 0
    // the color of the text and of the chevron
    readonly property color foreground: control.Theme.dark ? "#ffffffff" : "#ff000000"

    implicitWidth: Math.max(44, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(44, implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 16
    rightPadding: 16
    topPadding: 18
    bottomPadding: 18
    // The keyboard gives the focus, a tap or a click does not, as with the style's buttons
    // (TextSelectionToolbarButton.qml): the text keeps it, and with it its selection
    focusPolicy: Qt.TabFocus
    // A word still being composed is in the text before clicked() (composedtext.h)
    onReleased: ComposedText.commit()

    background: Rectangle {
        radius: 12
        color: control.pressed ? (control.Theme.dark ? "#10ffffff" : "#10000000") : "transparent"
    }

    contentItem: Item {
        implicitWidth: control.chevron !== 0 ? 10 : label.implicitWidth
        implicitHeight: control.chevron !== 0 ? 10 : label.implicitHeight

        Text {
            id: label

            visible: control.chevron === 0
            anchors.fill: parent
            text: control.text
            elide: Text.ElideRight
            verticalAlignment: Text.AlignVCenter
            // the theme's family stands for the system's, as for the other buttons of the
            // selection (TextSelectionToolbarButton.qml)
            font.family: control.Theme.fontFamily !== "" ? control.Theme.fontFamily : Application.font.family
            // scaled by Theme.textScale as a Text is with the MediaQuery's scaler (flutter
            // 3.47.9: widgets/text.dart:750; :159-166), rounded as every size of the text
            // theme (textstyle.h)
            font.pixelSize: control.Theme.textTheme.labelLarge.copyWith(15).font.pixelSize
            font.letterSpacing: -0.15
            font.weight: Font.Normal
            color: control.foreground
        }

        // _CupertinoChevronPainter: half of a square turned by 45 degrees, a quarter in from
        // the side it points away from
        Shape {
            visible: control.chevron !== 0
            anchors.centerIn: parent
            width: 10
            height: 10
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                id: chevronPath

                readonly property real shift: 10 / 4 * (control.chevron < 0 ? 1 : -1)

                strokeColor: control.foreground
                strokeWidth: 2
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                startX: 5 + chevronPath.shift
                startY: 0

                PathLine {
                    x: (control.chevron < 0 ? 0 : 10) + chevronPath.shift
                    y: 5
                }

                PathLine {
                    x: 5 + chevronPath.shift
                    y: 10
                }
            }
        }
    }
}
