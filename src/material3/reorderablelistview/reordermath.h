// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the places of
// its SliverReorderableList (widgets/reorderable_list.dart) and the steps of its
// EdgeDraggingAutoScroller (widgets/scrollable_helpers.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Short references: RL is flutter: widgets/reorderable_list.dart, SH is flutter:
// widgets/scrollable_helpers.dart.

#pragma once

#include <QtCore/QList>

namespace Material3 {

// The places of a list whose rows are put into another order, as functions, and nothing an app
// uses. All of them are along the axis of the list, in one system of coordinates that grows to
// the bottom or to the right, also in a list that is reversed: one whose first row is at the
// bottom or on the right.
//
// The source has no room between its rows. Here a ListView may have one, its spacing, which
// belongs to the gap that a row leaves and takes, and not to the row.
struct ReorderMath
{
    // A row that exists, where it is on its way to (targetGeometry(), RL:1381-1385)
    struct Row
    {
        int index = 0;
        double start = 0.0;
        double extent = 0.0;
    };

    // The dragged row, whose own place in the list stays where it was
    struct Drag
    {
        int index = 0;
        double start = 0.0;
        double extent = 0.0;
    };

    // The index before which the dragged row would be put now, counted with that row still in
    // its place, so from 0 to the count (_dragUpdateItems(), RL:1041-1117). The rows ascend; the
    // index is the one it had until now.
    static int insertIndex(const QList<Row> &rows, const Drag &drag, int index, bool reversed);

    // How far a row moves to make the gap (updateForGap(), RL:1315-1332)
    static double gapOffset(int index, int dragIndex, int insertIndex, double gap, bool reversed);

    // Where the dragged row goes when it is let go (_dragEnd(), RL:942-976): beside the row before
    // the gap, or, where there is none, the one behind it. The source asks for the second only at
    // the ends of the list, which it knows by the number of the rows that exist (RL:953), so in a
    // reversed list that has not made all of its rows it takes the last of them for the end; and it
    // has rows beyond both edges, where a ListView makes none while it is scrolled up in steps. own
    // is the place the row has in the list, also the answer when neither of the two exists.
    static double dropStart(const QList<Row> &rows, const Drag &drag, double own, int insertIndex,
                            double spacing, bool reversed);

    // The index the row has afterwards (_handleReorderItem(), RL:1022-1025)
    static int newIndex(int oldIndex, int insertIndex)
    {
        return insertIndex > oldIndex ? insertIndex - 1 : insertIndex;
    }

    // One step of the scrolling while a row is held beyond an edge
    static constexpr double overDragMax = 20.0; // SH:256
    // Where the list scrolls to next, or the place it has (_scroll(), SH:271-306). The view is
    // the part of the content that is seen, from the position on.
    static double scrollTarget(double position, double minimum, double maximum, double viewExtent,
                               const Drag &drag, bool reversed);
    // How long a step takes: whole milliseconds (SH:313)
    static double scrollDuration(double velocityScalar);
};

} // namespace Material3
