// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): applySurfaceTint of its ElevationOverlay
// (elevation_overlay.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtQml/qqmlregistration.h>
#include <QtGui/QColor>
#include <QtCore/QObject>

namespace Material3 {

// The singleton ElevationOverlay: how the source shows the elevation of a surface with
// color. In QML: ElevationOverlay.applySurfaceTint(color, Theme.colorScheme.surfaceTint,
// elevation).
class ElevationOverlay : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    explicit ElevationOverlay(QObject *parent = nullptr);

    // ElevationOverlay.applySurfaceTint (elevation_overlay.dart:31-39): color with
    // surfaceTint laid over it, the more opaque the higher the elevation. A surfaceTint that
    // is not valid (null in the source) or is transparent black returns color unchanged.
    Q_INVOKABLE static QColor applySurfaceTint(const QColor &color, const QColor &surfaceTint,
                                               double elevation);
};

} // namespace Material3
