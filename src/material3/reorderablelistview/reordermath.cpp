// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see reordermath.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "reordermath.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

int ReorderMath::insertIndex(const QList<Row> &rows, const Drag &drag, int index, bool reversed)
{
    const double proxyStart = drag.start;
    const double proxyEnd = drag.start + drag.extent;
    int found = index;
    for (const Row &row : rows) {
        const double start = row.start;
        const double end = row.start + row.extent;
        const double middle = row.start + row.extent / 2.0;
        if (reversed) {
            if (row.index == drag.index)
                continue;
            if (end >= proxyEnd && proxyEnd >= middle)
                return row.index;
            if (middle >= proxyStart && proxyStart >= start)
                return row.index + 1;
            if (start > proxyEnd && found < row.index + 1)
                found = row.index + 1;
            else if (proxyStart > end && found > row.index)
                found = row.index;
        } else if (row.index == drag.index) {
            // its own place, which does not end the search (RL:1084-1089)
            if (middle <= proxyEnd && proxyEnd <= end)
                found = drag.index;
        } else {
            if (start <= proxyStart && proxyStart <= middle)
                return row.index;
            if (middle <= proxyEnd && proxyEnd <= end)
                return row.index + 1;
            if (end < proxyStart && found < row.index + 1)
                found = row.index + 1;
            else if (proxyEnd < start && found > row.index)
                found = row.index;
        }
    }
    return found;
}

double ReorderMath::gapOffset(int index, int dragIndex, int insertIndex, double gap, bool reversed)
{
    if (insertIndex < dragIndex && index < dragIndex && index >= insertIndex)
        return reversed ? -gap : gap;
    if (insertIndex > dragIndex && index > dragIndex && index < insertIndex)
        return reversed ? gap : -gap;
    return 0.0;
}

double ReorderMath::dropStart(const QList<Row> &rows, const Drag &drag, double own, int insertIndex,
                              double spacing, bool reversed)
{
    if (insertIndex == drag.index || insertIndex == drag.index + 1)
        return own;
    const auto find = [&rows](int index) {
        return std::find_if(rows.cbegin(), rows.cend(),
                            [index](const Row &row) { return row.index == index; });
    };
    // the row before the gap along the axis, and the one behind it
    const auto before = find(reversed ? insertIndex : insertIndex - 1);
    if (before != rows.cend())
        return before->start + before->extent + spacing;
    const auto behind = find(reversed ? insertIndex - 1 : insertIndex);
    if (behind != rows.cend())
        return behind->start - drag.extent - spacing;
    return own;
}

double ReorderMath::scrollTarget(double position, double minimum, double maximum, double viewExtent,
                                 const Drag &drag, bool reversed)
{
    const double before = position - drag.start;
    const double after = drag.start + drag.extent - (position + viewExtent);
    const bool toStart = before > 0.0 && position > minimum;
    const bool toEnd = after > 0.0 && position < maximum;
    double target = position;
    // the edge that is asked first is that of the first row (SH:271-306)
    if (toStart && !(reversed && toEnd))
        target = std::max(minimum, position - std::min(before, overDragMax));
    else if (toEnd)
        target = std::min(maximum, position + std::min(after, overDragMax));
    // less than a pixel is no step (SH:308-312)
    return std::abs(target - position) < 1.0 ? position : target;
}

double ReorderMath::scrollDuration(double velocityScalar)
{
    return velocityScalar > 0.0 ? std::round(1000.0 / velocityScalar) : 0.0;
}

} // namespace Material3
