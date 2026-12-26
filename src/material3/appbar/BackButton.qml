// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its BackButton and BackButtonIcon
// (action_buttons.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A standard IconButton with the back icon of the platform: the source's BackButton
// (action_buttons.dart:190-203). An extra type of this style (docs/decisions/0015).
//
//     AppBar {
//         title: qsTr("Details")
//         leading: BackButton {
//             onClicked: stack.pop()
//         }
//     }
//
// The icon is arrow_back on Android, Fuchsia, Linux and Windows and
// arrow_back_ios_new_rounded on iOS and macOS, by Theme.platform (action_buttons.dart:
// 138-147); both are drawn mirrored in a mirrored layout, as their matchTextDirection in
// the table of icon names has it (Icon.qml). What a press does is the app's clicked():
// the source's default, Navigator.maybePop (action_buttons.dart:197), belongs to a route
// stack the style does not have. AppBar puts one into its leading slot by itself and tells
// a press as backRequested().
//
// The tooltip is "Back", the source's backButtonTooltip (material_localizations.dart:1077;
// action_buttons.dart:54, 199-202), which an IconButton also takes as its name for
// assistive technology; English, for the app to translate (docs/decisions/0018). Sizes and
// colors are IconButton's; in an AppBar's leading slot the icon has the bar's foreground
// color.
//
// Not ported: ActionIconTheme's backButtonIconBuilder, style.
IconButton {
    id: control

    tooltip: qsTr("Back")
    icon.name: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? "arrow_back_ios_new_rounded" : "arrow_back"
}
