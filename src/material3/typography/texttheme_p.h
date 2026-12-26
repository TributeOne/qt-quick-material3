// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see texttheme.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include "texttheme.h"

#include <QtCore/QAtomicInt>
#include <QtCore/QSharedData>

namespace Material3 {

// What the copies of a text theme share. For texttheme.cpp and for Typography, which fills
// it.
class TextThemeData : public QSharedData
{
public:
    TextStyle styles[TextTheme::StyleCount];

    // The emphasized variants of the styles, each made of its baseline style
    // (emphasizedStyle() below) when the first of them is read: a theme whose emphasized
    // styles nobody reads does not build their fonts. emphasizedMade is 1 once they are
    // there; texttheme.cpp fills them under a lock, since a theme is shared between threads
    // as Typography's results are.
    mutable TextStyle emphasized[TextTheme::StyleCount];
    mutable QAtomicInt emphasizedMade;
};

// The emphasized variant of the style at index (a TextTheme::Style) of a text theme, given
// that style: the same style in the weight of _M3ETypography.englishLike
// (generated/typography_defaults_m3e.g.dart). An empty style stays empty. In typography.cpp,
// where the geometry of the styles is; for texttheme.cpp.
TextStyle emphasizedStyle(const TextStyle &baseline, int index);

} // namespace Material3
