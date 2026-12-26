// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the color of its Scaffold.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// Qt's Page with the color the source's Scaffold has: a page of an app, with a header, an
// AppBar for example, above its content and a footer below it.
//
// Of the Scaffold only the color is here, scaffoldBackgroundColor, which is the surface
// color of the color scheme (scaffold.dart:3427, theme_data.dart:549), as in
// ApplicationWindow. What else a Scaffold does, the places of a snack bar and of a floating
// action button, the drawers, the insets it takes from its body and its way above the
// on-screen keyboard, is the app's.
T.Page {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding, implicitHeaderWidth, implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0) + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))

    background: Rectangle {
        color: control.Theme.colorScheme.surface
    }
}
