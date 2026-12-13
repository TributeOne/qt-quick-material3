// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// ScrollbarPainter (widgets/scrollbar.dart), with the numbers of the Material library's
// Scrollbar (the package material_ui 1.13.0, https://github.com/flutter/packages:
// scrollbar.dart) and of the CupertinoScrollbar it shows on iOS (the package cupertino_ui
// 1.1.8, same repository: scrollbar.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: SB is flutter: widgets/scrollbar.dart, MS the scrollbar.dart of
// material_ui, CS that of cupertino_ui.

#pragma once

#include "color/colorscheme.h"
#include "theme/theme.h"

#include <QtGui/QColor>
#include <QtCore/QLineF>
#include <QtCore/QMarginsF>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>

// Where a scroll bar is and what it looks like, as functions without state: the inside of
// ScrollIndicator and ScrollBar, and nothing an app uses.
namespace Material3::Scrollbar {

// What is scrolled along the bar. place is how far its start is above the upper edge of the
// view (or left of the left one): 0 at the start, content - viewport at the end, below or
// above that where the list is past an end.
struct Metrics
{
    double viewport = 0.0;
    double content = 0.0;
    double place = 0.0;

    double extent() const { return content - viewport; }
    // Whether there is something to scroll (SB:560-563); not for a content without an end
    // (SB:657-661) or one that is not known
    bool isScrollable() const;
};

// The measures of a bar
struct Shape
{
    double thickness = 0.0;
    double radius = 0.0;
    double crossAxisMargin = 0.0; // the distance from the edge
    double mainAxisMargin = 0.0; // the distance from the ends
    double minLength = 0.0;
    double minOverscrollLength = 0.0; // the least length while the list is past an end

    bool operator==(const Shape &other) const;
};

// The measures at rest (MS:12-16, 326-385; CS:16-33, 116-127)
Shape shape(Theme::Platform platform);

struct Geometry
{
    bool shown = false; // else the rest says nothing
    QRectF track;
    QRectF thumb;
    QLineF border; // the line at the inner side of the track
    double travel = 0.0; // how far the thumb can go
    double offset = 0.0; // how far it is, 0 to travel
};

// The bar at an edge of an item of the given size, which counts from that edge: a thumb that
// is thicker than at rest reaches out of the item on the other side. insets are the source's
// padding, what the bar keeps away from the item's edges (SB:405-468, 572-667, 705-714).
Geometry geometry(const QSizeF &size, Qt::Edge edge, const QMarginsF &insets,
                  const Metrics &metrics, const Shape &shape);

// Where a press of a finger takes the thumb: in 48 by 48 around its middle as well as on it
// (SB:807-812)
QRectF touchArea(const QRectF &thumb);
// Where a mouse brings a bar back that is not seen: beside all of the track, as far from the
// edge as the area of a finger goes (SB:762-774). One that is seen is hovered on its track only
// (SB:776-785).
QRectF hoverArea(const Geometry &geometry);

// A drag of the thumb: the pointer at its start and at the last move, along the bar, and the
// thumb's offset at the start
struct Drag
{
    double start = 0.0;
    double last = 0.0;
    double offset = 0.0;
};

// The place of the list for a pointer that drags the thumb (_getPrimaryDelta, SB:1638-1705):
// the way from the start of the drag; where that would go against the direction of the pointer,
// because the content became longer or shorter meanwhile, the way from the last move, if
// followsContent. It stays between the ends, as on the desktop.
double draggedPlace(const Geometry &geometry, const Metrics &metrics, const Drag &drag,
                    double pointer, bool followsContent = true);

// The place of the list one page further or back: four fifths of the view (SB:1878-1884;
// flutter: widgets/scrollable_helpers.dart:446)
double pagedPlace(const Metrics &metrics, bool forward);

// The colors. hover is how far the thumb is on its way to the color of a hover, 0 to 1;
// trackVisible whether the bar shows its track when it stays (MS:256-294; CS:23-26)
QColor thumbColor(Theme::Platform platform, const ColorScheme &colors, bool dark, double hover,
                  bool dragged, bool trackVisible);
QColor trackColor(const ColorScheme &colors, bool dark); // MS:296-309
QColor trackBorderColor(const ColorScheme &colors, bool dark); // MS:311-324

} // namespace Material3::Scrollbar
