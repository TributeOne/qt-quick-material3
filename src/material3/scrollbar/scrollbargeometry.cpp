// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework and Flutter's Material and Cupertino libraries, see
// scrollbargeometry.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "scrollbargeometry.h"

#include "color/colormath.h"

#include <algorithm>
#include <cmath>

namespace Material3::Scrollbar {

bool Metrics::isScrollable() const
{
    // precisionErrorTolerance (flutter: foundation/constants.dart:71)
    return std::isfinite(content) && std::isfinite(place) && extent() > 1e-10;
}

bool Shape::operator==(const Shape &other) const
{
    return thickness == other.thickness && radius == other.radius
            && crossAxisMargin == other.crossAxisMargin && mainAxisMargin == other.mainAxisMargin
            && minLength == other.minLength && minOverscrollLength == other.minOverscrollLength;
}

Shape shape(Theme::Platform platform)
{
    // The Material bar never sets the length in an overscroll, so it is that of the
    // RawScrollbar below it: minThumbLength, 18 (SB:40, 998, 1434)
    constexpr double rawMinLength = 18.0;

    switch (platform) {
    case Theme::IOS:
        // CS:16-17, 32-33, 116, 123
        return { 3.0, 1.5, 3.0, 3.0, 36.0, 8.0 };
    case Theme::Android:
        // MS:12, 15, 336, 381-385
        return { 4.0, 0.0, 0.0, 0.0, 48.0, rawMinLength };
    default:
        // MS:12-16, 381-385
        return { 8.0, 8.0, 2.0, 0.0, 48.0, rawMinLength };
    }
}

// _setThumbExtent (SB:430-468)
static double thumbLength(const Metrics &metrics, const Shape &shape, double traversable,
                          double insets)
{
    const double viewport = metrics.viewport;
    // ScrollMetrics.extentInside (flutter: widgets/scroll_metrics.dart)
    const double inside = viewport - std::clamp(-metrics.place, 0.0, viewport)
            - std::clamp(metrics.place - metrics.extent(), 0.0, viewport);
    const double fractionVisible =
            std::clamp((inside - insets) / (metrics.content - insets), 0.0, 1.0);
    const double length = std::max(std::min(traversable, shape.minOverscrollLength),
                                   traversable * fractionVisible);

    double minLength = std::min(shape.minLength, traversable);
    // Past an end the thumb may become shorter than that, down to minOverscrollLength with a
    // fifth of the view gone; at an end exactly nothing is gone
    const double fractionOverscrolled = 1.0 - inside / viewport;
    if (!(metrics.place > 0.0 && metrics.place < metrics.extent()))
        minLength *= 1.0 - std::clamp(fractionOverscrolled, 0.0, 0.2) / 0.2;
    return std::clamp(length, minLength, traversable);
}

Geometry geometry(const QSizeF &size, Qt::Edge edge, const QMarginsF &insets,
                  const Metrics &metrics, const Shape &shape)
{
    const bool vertical = edge == Qt::LeftEdge || edge == Qt::RightEdge;
    const double before = vertical ? insets.top() : insets.left();
    const double after = vertical ? insets.bottom() : insets.right();
    const double trackLength = metrics.viewport - before - after;
    const double traversable = trackLength - 2.0 * shape.mainAxisMargin;

    Geometry result;
    if (!metrics.isScrollable() || !(traversable > 0.0)) // SB:655-668
        return result;
    result.shown = true;

    const double length = thumbLength(metrics, shape, traversable, before + after);
    result.travel = traversable - length;
    // SB:705-714
    result.offset = std::clamp(metrics.place / metrics.extent(), 0.0, 1.0) * result.travel;
    const double start = before + shape.mainAxisMargin + result.offset;

    // SB:582-627
    const double trackThickness = shape.thickness + 2.0 * shape.crossAxisMargin;
    double cross = 0.0;
    double border = 0.0;
    switch (edge) {
    case Qt::LeftEdge:
    case Qt::TopEdge:
        cross = edge == Qt::LeftEdge ? insets.left() : insets.top();
        border = cross + trackThickness;
        break;
    case Qt::RightEdge:
        cross = size.width() - insets.right() - trackThickness;
        border = cross;
        break;
    case Qt::BottomEdge:
        cross = size.height() - insets.bottom() - trackThickness;
        border = cross;
        break;
    }
    if (vertical) {
        result.track = QRectF(cross, before, trackThickness, trackLength);
        result.thumb = QRectF(cross + shape.crossAxisMargin, start, shape.thickness, length);
        result.border = QLineF(border, before, border, before + trackLength);
    } else {
        result.track = QRectF(before, cross, trackLength, trackThickness);
        result.thumb = QRectF(start, cross + shape.crossAxisMargin, length, shape.thickness);
        result.border = QLineF(before, border, before + trackLength, border);
    }
    return result;
}

QRectF touchArea(const QRectF &thumb)
{
    constexpr double minInteractiveSize = 48.0; // SB:41
    QRectF area(0.0, 0.0, minInteractiveSize, minInteractiveSize);
    area.moveCenter(thumb.center());
    return area.united(thumb);
}

QRectF hoverArea(const Geometry &geometry)
{
    return geometry.track.united(touchArea(geometry.thumb));
}

double draggedPlace(const Geometry &geometry, const Metrics &metrics, const Drag &drag,
                    double pointer, bool followsContent)
{
    if (!geometry.shown || !(geometry.travel > 0.0))
        return metrics.place;
    // getTrackToScroll (SB:682-687)
    const auto inContent = [&](double way) { return metrics.extent() * way / geometry.travel; };
    const double fromStart = pointer - drag.start;
    double place = inContent(drag.offset + fromStart);
    if (followsContent
        && ((fromStart > 0.0 && place < metrics.place)
            || (fromStart < 0.0 && place > metrics.place))) {
        place = metrics.place + inContent(pointer - drag.last);
    }
    return std::clamp(place, 0.0, metrics.extent());
}

double pagedPlace(const Metrics &metrics, bool forward)
{
    const double page = 0.8 * metrics.viewport;
    return std::clamp(metrics.place + (forward ? page : -page), 0.0, metrics.extent());
}

QColor thumbColor(Theme::Platform platform, const ColorScheme &colors, bool dark, double hover,
                  bool dragged, bool trackVisible)
{
    if (platform == Theme::IOS) // CS:23-26
        return dark ? QColor(255, 255, 255, 0x80) : QColor(0, 0, 0, 0x59);

    if (dragged)
        return withOpacity(colors.onSurface(), dark ? 0.75 : 0.6); // MS:264, 270
    const QColor hovered = withOpacity(colors.onSurface(), dark ? 0.65 : 0.5); // MS:265, 271
    // at once, and whether hovered or not (MS:282-286)
    if (trackVisible)
        return hovered;
    const QColor idle = platform == Theme::Android
            // ThemeData.highlightColor, made opaque (MS:267, 273; theme_data.dart:595)
            ? (dark ? QColor(0xcc, 0xcc, 0xcc) : QColor(0xbc, 0xbc, 0xbc))
            : withOpacity(colors.onSurface(), dark ? 0.3 : 0.1); // MS:268, 274
    return mixColors(idle, hovered, hover);
}

QColor trackColor(const ColorScheme &colors, bool dark)
{
    return withOpacity(colors.onSurface(), dark ? 0.05 : 0.03); // MS:303-304
}

QColor trackBorderColor(const ColorScheme &colors, bool dark)
{
    return withOpacity(colors.onSurface(), dark ? 0.25 : 0.1); // MS:318-319
}

} // namespace Material3::Scrollbar
