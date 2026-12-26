// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the default constraints of its SearchBar
// (generated/search_bar_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQml

// The type of SearchBar.constraints: the four limits of the source's BoxConstraints. Not for
// apps to create; an app sets the values on a search bar:
//
//     SearchBar {
//         constraints.minHeight: 48
//     }
//
// The defaults are BoxConstraints(minWidth: 360.0, maxWidth: 800.0, minHeight: 56.0)
// (generated/search_bar_defaults_m3.g.dart:67-68), with the maxHeight that BoxConstraints has
// when none is given, double.infinity (flutter: rendering/box.dart:106).
//
// Limits that contradict each other, a minimum above the maximum, are taken as they are, as
// the source's release build does: its debug build asserts that they are normalized
// (flutter: rendering/proxy_box.dart:219-220, rendering/box.dart:538-541, :617), its release
// build clamps a size between them with clampDouble, which gives the minimum for a size below
// it and the maximum for every other (dart:ui math.dart:13-24).
QtObject {
    id: limits

    property real minWidth: 360
    property real maxWidth: 800
    property real minHeight: 56
    property real maxHeight: Infinity

    // The width within the limits that is nearest to width (flutter: rendering/box.dart:263-266)
    function constrainWidth(width: real): real {
        return limits.clampDouble(width, limits.minWidth, limits.maxWidth);
    }

    // The height within the limits that is nearest to height (flutter:
    // rendering/box.dart:270-273)
    function constrainHeight(height: real): real {
        return limits.clampDouble(height, limits.minHeight, limits.maxHeight);
    }

    // dart:ui math.dart:13-24, without its assertion
    function clampDouble(x: real, min: real, max: real): real {
        if (x < min)
            return min;
        if (x > max)
            return max;
        if (isNaN(x))
            return max;
        return x;
    }
}
