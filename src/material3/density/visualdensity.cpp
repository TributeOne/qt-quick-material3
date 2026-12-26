// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see visualdensity.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "visualdensity.h"

#include <QtCore/QDebug>
#include <QtCore/QtNumeric>

namespace Material3 {

namespace {

// A number QML gave, between the bounds the source asserts (theme_data.dart:3346-3349)
qreal bounded(qreal value, const char *name)
{
    if (qIsNaN(value)) {
        qWarning("Material3: VisualDensity.%s is not a number, 0 is taken", name);
        return 0.0;
    }
    if (value < VisualDensity::minimumDensity || value > VisualDensity::maximumDensity) {
        const qreal kept = qBound(VisualDensity::minimumDensity, value,
                                  VisualDensity::maximumDensity);
        qWarning("Material3: VisualDensity.%s %g lies outside %g to %g, %g is taken", name,
                 value, VisualDensity::minimumDensity, VisualDensity::maximumDensity, kept);
        return kept;
    }
    return value;
}

} // namespace

VisualDensity::VisualDensity(const QString &name)
{
    if (name == QLatin1String("standard"))
        *this = standard();
    else if (name == QLatin1String("comfortable"))
        *this = comfortable();
    else if (name == QLatin1String("compact"))
        *this = compact();
    else {
        m_valid = false;
        qWarning().noquote() << "Material3: there is no VisualDensity named" << ('"' + name + '"')
                             << "(standard, comfortable, compact)";
    }
}

void VisualDensity::setHorizontal(qreal horizontal)
{
    m_horizontal = bounded(horizontal, "horizontal");
}

void VisualDensity::setVertical(qreal vertical)
{
    m_vertical = bounded(vertical, "vertical");
}

} // namespace Material3
