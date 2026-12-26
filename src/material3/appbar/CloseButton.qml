// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its CloseButton and CloseButtonIcon
// (action_buttons.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A standard IconButton with the icon close: the source's CloseButton
// (action_buttons.dart:260-272), what an AppBar of a fullscreen dialog has in its leading
// slot (app_bar.dart:1040). An extra type of this style (docs/decisions/0015).
//
// The icon is close on every platform (action_buttons.dart:228). What a press does is the
// app's clicked(), as with BackButton. The tooltip, and with it the name for assistive
// technology, is "Close", the source's closeButtonTooltip
// (material_localizations.dart:1083; action_buttons.dart:54, 268-271), in English for the
// app to translate (docs/decisions/0018).
//
// Not ported: ActionIconTheme's closeButtonIconBuilder, style.
IconButton {
    tooltip: qsTr("Close")
    icon.name: "close"
}
