// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the default inset of its floating SnackBar
// (generated/snackbar_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQml

// The type of SnackBar.margin: the four distances of the source's EdgeInsets. Not for
// apps to create; an app sets the values on a snack bar:
//
//     SnackBar {
//         behavior: SnackBar.Floating
//         margin.bottom: 24
//     }
//
// The defaults are the inset of the floating bar, insetPadding:
// EdgeInsets.fromLTRB(15.0, 5.0, 15.0, 10.0) (snackbar_defaults_m3.g.dart:55).
QtObject {
    property real left: 15
    property real top: 5
    property real right: 15
    property real bottom: 10
}
