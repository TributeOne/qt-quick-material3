// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the values below are the elevations its components'
// defaults are generated with (generated/*_defaults_m3.g.dart), under the level names its
// elevation_overlay.dart gives them. The source has no class that names them; the grouping
// is this project's.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtCore/QObject>

namespace Material3 {

// The singleton Elevations: the elevation levels of Material 3, in logical pixels above
// the surface below, as the source's elevation arguments take them. Each value is cited
// with the line that names the level and one line of generated defaults that uses it; the
// source writes the number out wherever a component uses it. C++ code reads the same
// constants: Material3::Elevations::level3.
class Elevations : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal level0 MEMBER level0 CONSTANT FINAL)
    Q_PROPERTY(qreal level1 MEMBER level1 CONSTANT FINAL)
    Q_PROPERTY(qreal level2 MEMBER level2 CONSTANT FINAL)
    Q_PROPERTY(qreal level3 MEMBER level3 CONSTANT FINAL)
    Q_PROPERTY(qreal level4 MEMBER level4 CONSTANT FINAL)
    Q_PROPERTY(qreal level5 MEMBER level5 CONSTANT FINAL)
    QML_ELEMENT
    QML_SINGLETON

public:
    // elevation_overlay.dart:164, app_bar_defaults_m3.g.dart:13
    static constexpr qreal level0 = 0.0;
    // elevation_overlay.dart:165, card_defaults_m3.g.dart:12
    static constexpr qreal level1 = 1.0;
    // elevation_overlay.dart:166, app_bar_defaults_m3.g.dart:14
    static constexpr qreal level2 = 3.0;
    // elevation_overlay.dart:167, dialog_defaults_m3.g.dart:14
    static constexpr qreal level3 = 6.0;
    // elevation_overlay.dart:168, fab_defaults_m3.g.dart:15
    static constexpr qreal level4 = 8.0;
    // elevation_overlay.dart:169. No generated defaults of Material 3 use this level.
    static constexpr qreal level5 = 12.0;
};

} // namespace Material3
