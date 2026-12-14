// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the layout of
// its OverflowBar, the render object _RenderOverflowBar (widgets/overflow_bar.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#pragma once

#include <QtCore/QList>
#include <QtCore/QPointF>
#include <QtCore/QSizeF>

namespace Material3 {

// Where the source's OverflowBar puts its children, as a function of their sizes: the buttons of
// a dialog (DialogButtonBoxLayout) and the actions of a MaterialBanner (OverflowBarLayout). In a
// row at the end edge, each centered on the height of the highest (MainAxisAlignment.end), or,
// where the row is wider than the room, all of them below each other, the first on top, each at
// the end edge with nothing between them (OverflowBarAlignment.end, VerticalDirection.down).
// Mirrored the end edge is the left one.
struct OverflowRow
{
    // flutter: widgets/overflow_bar.dart:520, 545, 539: of the row and of the column, whichever is
    // shown
    qreal rowWidth = 0.0;
    qreal rowHeight = 0.0;
    qreal columnHeight = 0.0;
    // flutter: widgets/overflow_bar.dart:522
    bool overflowing = false;
    // The upper left corners
    QList<QPointF> places;

    static OverflowRow of(const QList<QSizeF> &sizes, qreal width, qreal spacing, bool mirrored);
};

} // namespace Material3
