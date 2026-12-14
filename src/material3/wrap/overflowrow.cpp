// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see overflowrow.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "overflowrow.h"

namespace Material3 {

OverflowRow OverflowRow::of(const QList<QSizeF> &sizes, qreal width, qreal spacing, bool mirrored)
{
    OverflowRow row;
    for (const QSizeF &size : sizes) {
        row.rowWidth += size.width();
        row.columnHeight += size.height();
        row.rowHeight = qMax(row.rowHeight, size.height());
    }
    row.rowWidth += spacing * qMax(0, int(sizes.size()) - 1);
    row.overflowing = row.rowWidth > width;

    row.places.reserve(sizes.size());
    if (row.overflowing) {
        // flutter: widgets/overflow_bar.dart:524-539
        qreal y = 0.0;
        for (const QSizeF &size : sizes) {
            row.places.append(QPointF(mirrored ? 0.0 : width - size.width(), y));
            y += size.height();
        }
        return row;
    }
    // flutter: widgets/overflow_bar.dart:543-578
    qreal x = mirrored ? row.rowWidth : width - row.rowWidth;
    for (const QSizeF &size : sizes) {
        if (mirrored)
            x -= size.width();
        row.places.append(QPointF(x, (row.rowHeight - size.height()) / 2));
        x += mirrored ? -spacing : size.width() + spacing;
    }
    return row;
}

} // namespace Material3
