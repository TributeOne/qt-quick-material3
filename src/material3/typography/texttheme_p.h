// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see texttheme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "texttheme.h"

#include <QtCore/QSharedData>

namespace Material3 {

// What the copies of a text theme share. For texttheme.cpp and for Typography, which fills
// it.
class TextThemeData : public QSharedData
{
public:
    TextStyle styles[TextTheme::StyleCount];
};

} // namespace Material3
