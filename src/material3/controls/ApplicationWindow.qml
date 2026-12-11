// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the color of its Scaffold and the default text style
// of its Material.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

T.ApplicationWindow {
    id: window

    // What lies behind an app's content in the source: Scaffold's backgroundColor, which
    // defaults to ThemeData.scaffoldBackgroundColor (scaffold.dart:3427), which is the
    // surface color of the color scheme (theme_data.dart:547)
    color: window.Theme.colorScheme.surface

    // What text without a style of its own has in the source: the default text style below
    // a Material, the text theme's bodyMedium (material.dart:472). In Qt Quick Controls the
    // window's font is what its controls and its popups inherit, those of a fallback style
    // too: its family, size, weight and letter spacing reach every control that does not
    // set them itself, attribute by attribute. An app that wants another family sets
    // Theme.fontFamily on the window; assigning to the window's font replaces this binding.
    font: window.Theme.textTheme.bodyMedium.font
}
