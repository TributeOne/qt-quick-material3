// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the buttons of its toolbars of a selection,
// TextSelectionToolbarTextButton (text_selection_toolbar_text_button.dart) and
// DesktopTextSelectionToolbarButton (desktop_text_selection_toolbar_button.dart), both a
// TextButton with a style of their own.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// One button of the toolbar of a selection or of the pointer's menu: the inside of
// TextSelectionToolbar and DesktopTextSelectionToolbar, not for apps. It is the style's text
// button made of the same pieces (ButtonGeometry, ButtonContainer, ButtonContent) with the
// styleFrom of the source's two buttons: a rectangle without a fill, the label at the start,
// and the state layer in the color of the label.
//
// - In the toolbar (desktop false): at least kMinInteractiveDimension square, 14.5 of padding
//   at the toolbar's ends and 9.5 between the buttons, black or white while the color scheme is
//   the default one, else onSurface (text_selection_toolbar_text_button.dart:45-46, :141-191).
//   The label's style is the weight 400 and nothing else: the button's Material puts the
//   button's textStyle in place of the text style around it (material.dart:472,
//   button_style_button.dart:630), so it has the default size of 14 (flutter:
//   painting/text_painter.dart:41), no letter spacing and its font's own height.
// - In the pointer's menu (desktop true): at least 48 x 36, a padding of 20, 0, 20, 3, both
//   changed by the visual density, the label of 14 with a letter spacing of -0.15 and its
//   font's own height, on one line cut with an ellipsis, black at 87 % or white
//   (desktop_text_selection_toolbar_button.dart:14-21, :39-85).
//
// The label is set in the theme's font family. The source's buttons name none, so that its
// app shows them in the system's font, which the theme's family does not reach (SCENES.md,
// text_selection); a family of the theme is what this style has for the system's.
T.Button {
    id: control

    // Which of the two buttons
    property bool desktop: false
    // Where it stands among count buttons (getPadding, text_selection_toolbar_text_button.dart:
    // 86-121): only the ends have the larger padding at their outer side
    property int position: 0
    property int count: 1
    // The corners of the container that the toolbar's shape clips (Clip.antiAlias,
    // text_selection_toolbar.dart:777)
    property real topLeftRadius: 0
    property real topRightRadius: 0
    property real bottomLeftRadius: 0
    property real bottomRightRadius: 0

    // The parts, for measuring and tests
    readonly property Item labelItem: content.labelItem

    // Whether the label's color is the default scheme's: there is no seed color, and no
    // onSurface was set in its place (theme.h)
    readonly property bool defaultScheme: !control.Theme.colorSchemeSeed.valid && !("onSurface" in control.Theme.colorSchemeOverrides)
    readonly property color foregroundColor: control.desktop ? (control.Theme.dark ? "#ffffffff" : "#dd000000") : !control.defaultScheme ? control.Theme.colorScheme.onSurface : control.Theme.dark ? "#ffffffff" : "#ff000000"

    // text_selection_toolbar_text_button.dart:45-46
    readonly property real middlePadding: 9.5
    readonly property real endPadding: 14.5

    implicitWidth: geometry.implicitWidth
    implicitHeight: geometry.implicitHeight
    leftInset: geometry.horizontalInset
    rightInset: geometry.horizontalInset
    topInset: geometry.verticalInset
    bottomInset: geometry.verticalInset
    leftPadding: geometry.leftPadding
    rightPadding: geometry.rightPadding
    topPadding: geometry.topPadding
    bottomPadding: geometry.bottomPadding
    // 14 and the weight 400 (text_selection_toolbar_text_button.dart:182-186, see above), with a
    // spacing of -0.15 in the menu (desktop_text_selection_toolbar_button.dart:14-19)
    font.family: control.Theme.textTheme.labelLarge.font.family
    // scaled by Theme.textScale as a Text is with the MediaQuery's scaler (flutter 3.47.9:
    // widgets/text.dart:750), rounded as every size of the text theme (textstyle.h)
    font.pixelSize: control.Theme.textTheme.labelLarge.copyWith(14).font.pixelSize
    font.letterSpacing: control.desktop ? -0.15 : 0
    font.weight: Font.Normal
    // The keyboard gives the focus, a tap or a click does not, as with the style's buttons
    // (TextButton.qml): the text keeps it, and with it its selection
    focusPolicy: Qt.TabFocus
    // A word still being composed is in the text before clicked() (composedtext.h)
    onReleased: ComposedText.commit()

    ButtonGeometry {
        id: geometry

        control: control
        // kMinInteractiveDimension (text_selection_toolbar_text_button.dart:179); 48 x 36
        // (desktop_text_selection_toolbar_button.dart:78)
        minimumWidth: 48
        minimumHeight: control.desktop ? 36 : 48
        // getPadding (text_selection_toolbar_text_button.dart:86-109), 20, 0, 20, 3
        // (desktop_text_selection_toolbar_button.dart:21)
        paddingStart: control.desktop ? 20 : control.position === 0 ? control.endPadding : control.middlePadding
        paddingEnd: control.desktop ? 20 : control.position === control.count - 1 ? control.endPadding : control.middlePadding
        paddingTop: 0
        paddingBottom: control.desktop ? 3 : 0
    }

    // The source's padded tap target of a text button needs no room here: the toolbar gives each
    // button its size
    contentItem: ButtonContent {
        id: content

        text: control.text
        font: control.font
        // the font's own height, whole pixels (TextLeading, Run.h:483-485)
        lineHeight: TextLeading.pixelLineHeight(metrics.font.pixelSize, (metrics.ascent + metrics.descent) / metrics.font.pixelSize)
        color: control.foregroundColor
        mirrored: control.mirrored
        // AlignmentDirectional.centerStart (adaptive_text_selection_toolbar.dart:276),
        // Alignment.centerLeft (desktop_text_selection_toolbar_button.dart:73)
        horizontalAlignment: !control.desktop && control.mirrored ? Qt.AlignRight : Qt.AlignLeft
        // TextOverflow.ellipsis (desktop_text_selection_toolbar_button.dart:41)
        elide: control.desktop ? Text.ElideRight : Text.ElideNone
    }

    FontMetrics {
        id: metrics

        font: control.font
    }

    // The hover of a mouse, never that of a finger (HoverSensor.qml)
    HoverSensor {
        id: sensor
    }

    background: ButtonContainer {
        control: control
        hovered: sensor.hovered
        // no fill (text_selection_toolbar_text_button.dart:148, 176)
        color: "#00000000"
        // styleFrom's overlay from the foregroundColor at 0.1 pressed, 0.08 hovered and 0.1
        // focused (text_button.dart:264-274)
        overlayColor: Qt.rgba(control.foregroundColor.r, control.foregroundColor.g, control.foregroundColor.b, 1)
        pressedOpacity: 0.1
        hoverOpacity: 0.08
        focusOpacity: 0.1
        // RoundedRectangleBorder (text_selection_toolbar_text_button.dart:178,
        // desktop_text_selection_toolbar_button.dart:77)
        radius: 0
        topLeftRadius: control.topLeftRadius
        topRightRadius: control.topRightRadius
        bottomLeftRadius: control.bottomLeftRadius
        bottomRightRadius: control.bottomRightRadius
        antialiasing: true
    }
}
