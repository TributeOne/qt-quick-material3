// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its CupertinoDesktopTextSelectionToolbarButton
// (desktop_text_selection_toolbar_button.dart) and the CupertinoButton it is (button.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A button of CupertinoDesktopTextSelectionToolbar: the inside of the style's selection on macOS
// and not for apps. Short references: desktop_text_selection_toolbar_button.dart.
//
// As wide as the menu, a text of 14 with a letter spacing of -0.15 and weight 400 (:12-17),
// padded by 8, 2, 8, 5 (:20), at the left (:84). Under the mouse it is filled with
// CupertinoTheme's primary, rounded by 4, and its text is in primaryContrastingColor, the
// theme's primary and onPrimary (:62-90; material_ui: theme_data.dart:3155-3162); else black or
// white by the brightness. Pressed, its content is at 0.7 (pressedOpacity, :87). Values of the
// source; native; to be measured against NSTextView.
T.AbstractButton {
    id: control

    readonly property bool hoveredByMouse: hover.hovered

    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: implicitContentHeight + topPadding + bottomPadding
    leftPadding: 8
    topPadding: 2
    rightPadding: 8
    bottomPadding: 5
    // The keyboard gives the focus, a tap or a click does not, as with the style's buttons
    // (TextSelectionToolbarButton.qml): the text keeps it, and with it its selection
    focusPolicy: Qt.TabFocus
    // A word still being composed is in the text before clicked() (composedtext.h)
    onReleased: ComposedText.commit()

    HoverHandler {
        id: hover

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }

    background: Rectangle {
        radius: 4
        color: control.hoveredByMouse ? control.Theme.colorScheme.primary : "transparent"
    }

    contentItem: Text {
        text: control.text
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        opacity: control.pressed ? 0.7 : 1
        // the theme's family stands for the system's, as for the other buttons of the
        // selection (TextSelectionToolbarButton.qml)
        font.family: control.Theme.fontFamily !== "" ? control.Theme.fontFamily : Application.font.family
        // scaled by Theme.textScale as a Text is with the MediaQuery's scaler (flutter 3.47.9:
        // widgets/text.dart:750; :91-98), rounded as every size of the text theme (textstyle.h)
        font.pixelSize: control.Theme.textTheme.labelLarge.copyWith(14).font.pixelSize
        font.letterSpacing: -0.15
        font.weight: Font.Normal
        color: control.hoveredByMouse ? control.Theme.colorScheme.onPrimary : control.Theme.dark ? "#ffffffff" : "#ff000000"
    }
}
