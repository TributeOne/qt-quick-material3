// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework, see tablecolumnwidth.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "tablecolumnwidth.h"

#include <QtCore/QtNumeric>

#include <algorithm>

namespace Material3 {

// precisionErrorTolerance (flutter: foundation/constants.dart:71)
static constexpr qreal tolerance = 1e-10;

qreal TableColumnWidth::width(qreal content, qreal room) const
{
    switch (m_kind) {
    case Unset:
    case Intrinsic:
        return content;
    case Fixed:
        return m_value;
    case Fraction:
        return qIsFinite(room) ? m_value * room : 0;
    case Flex:
        return 0;
    case Max:
        return std::max(m_parts[0].width(content, room), m_parts[1].width(content, room));
    case Min:
        return std::min(m_parts[0].width(content, room), m_parts[1].width(content, room));
    }
    return content;
}

std::optional<qreal> TableColumnWidth::flex() const
{
    switch (m_kind) {
    case Intrinsic:
    case Flex:
        // the source asserts that a flex is above 0 (T:1114)
        return m_value > 0 ? std::optional(m_value) : std::nullopt;
    case Max:
    case Min: {
        const std::optional<qreal> a = m_parts[0].flex();
        const std::optional<qreal> b = m_parts[1].flex();
        if (!a || !b)
            return a ? a : b;
        return m_kind == Max ? std::max(*a, *b) : std::min(*a, *b);
    }
    default:
        return std::nullopt;
    }
}

QList<qreal> tableColumnWidths(const QList<TableColumn> &columns, qreal minimum, qreal maximum,
                               const std::function<qreal(int column)> &least)
{
    const int count = int(columns.size());
    QList<qreal> widths(count, 0);
    std::vector<std::optional<qreal>> flexes(count);
    qreal tableWidth = 0;
    qreal unflexedWidth = 0;
    qreal totalFlex = 0;
    // 1. What the columns want
    for (int x = 0; x < count; ++x) {
        widths[x] = std::max<qreal>(0, columns[x].width.width(columns[x].content, maximum));
        tableWidth += widths[x];
        flexes[x] = columns[x].width.flex();
        if (flexes[x])
            totalFlex += *flexes[x];
        else
            unflexedWidth += widths[x];
    }

    if (totalFlex > 0) {
        // 2. The columns with a flex grow until the table fills its room
        const qreal target = qIsFinite(maximum) ? maximum : minimum;
        if (tableWidth < target) {
            const qreal remaining = target - unflexedWidth;
            for (int x = 0; x < count; ++x) {
                if (!flexes[x])
                    continue;
                const qreal flexed = remaining * *flexes[x] / totalFlex;
                if (widths[x] < flexed) {
                    tableWidth += flexed - widths[x];
                    widths[x] = flexed;
                }
            }
        }
    } else if (tableWidth < minimum) {
        // 3. Without one all of them grow alike
        const qreal delta = (minimum - tableWidth) / count;
        for (qreal &width : widths)
            width += delta;
        tableWidth = minimum;
    }

    if (tableWidth <= maximum)
        return widths;

    // 4. Too wide: the columns with a flex shrink by it, down to their least width, and then all
    // of them alike
    QList<qreal> minWidths(count, 0);
    for (int x = 0; x < count; ++x) {
        minWidths[x] = std::clamp<qreal>(columns[x].width.width(least(x), maximum), 0, widths[x]);
    }
    qreal deficit = tableWidth - maximum;
    int available = count;
    while (deficit > tolerance && totalFlex > tolerance) {
        qreal newTotalFlex = 0;
        for (int x = 0; x < count; ++x) {
            if (!flexes[x])
                continue;
            const qreal newWidth = widths[x] - deficit * *flexes[x] / totalFlex;
            if (newWidth <= minWidths[x]) {
                deficit -= widths[x] - minWidths[x];
                widths[x] = minWidths[x];
                flexes[x].reset();
                --available;
            } else {
                deficit -= widths[x] - newWidth;
                widths[x] = newWidth;
                newTotalFlex += *flexes[x];
            }
        }
        totalFlex = newTotalFlex;
    }
    while (deficit > tolerance && available > 0) {
        const qreal delta = deficit / available;
        int newAvailable = 0;
        for (int x = 0; x < count; ++x) {
            const qreal availableDelta = widths[x] - minWidths[x];
            if (availableDelta <= 0)
                continue;
            if (availableDelta <= delta) {
                deficit -= availableDelta;
                widths[x] = minWidths[x];
            } else {
                deficit -= delta;
                widths[x] -= delta;
                ++newAvailable;
            }
        }
        available = newAvailable;
    }
    return widths;
}

} // namespace Material3
