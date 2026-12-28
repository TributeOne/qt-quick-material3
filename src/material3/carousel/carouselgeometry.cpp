// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): see carouselgeometry.h.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "carouselgeometry.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Material3 {

// precisionErrorTolerance (flutter 3.47.9: foundation/constants.dart)
static constexpr double precision = 1e-10;
// What rounding may leave of a view that is full; the source would build one more item of no
// extent there
static constexpr double nothing = 1e-6;

static double wholeIfNear(double value)
{
    const double whole = std::round(value);
    return std::abs(value - whole) < precision ? whole : value;
}

bool CarouselGeometry::operator==(const CarouselGeometry &other) const
{
    return viewport == other.viewport && count == other.count && infinite == other.infinite
            && itemExtent == other.itemExtent && weights == other.weights
            && shrinkExtent == other.shrinkExtent && consumeMaxWeight == other.consumeMaxWeight
            && base == other.base;
}

bool CarouselGeometry::isValid() const
{
    return viewport > 0.0 && count > 0 && step() > 0.0;
}

double CarouselGeometry::extent() const
{
    return std::clamp(itemExtent, 0.0, viewport);
}

double CarouselGeometry::unit() const
{
    return viewport / std::accumulate(weights.cbegin(), weights.cend(), 0.0);
}

double CarouselGeometry::step() const
{
    return weights.isEmpty() ? extent() : weights.first() * unit();
}

int CarouselGeometry::smallerWeights(const QList<int> &weights)
{
    return int(std::max_element(weights.cbegin(), weights.cend()) - weights.cbegin());
}

// The weights from the first largest one to the last largest one hold the last items together: the
// room that is kept is that after the last of them (:1393-1401)
int CarouselGeometry::itemsAtEnd() const
{
    if (!consumeMaxWeight)
        return int(weights.size());
    const int largest = weights.at(smallerWeights());
    return int(weights.lastIndexOf(largest)) - smallerWeights() + 1;
}

// Without weights the items one after the other, less the view (flutter 3.47.9:
// rendering/sliver_fixed_extent_list.dart). With them the last item comes to the last of the
// largest weights, by the room that is left after it (:1393-1401, 1442), or the last items fill
// the view.
double CarouselGeometry::maxPosition() const
{
    if (!isValid())
        return 0.0;
    if (weights.isEmpty())
        return std::max(0.0, count * extent() - viewport);
    return std::max(0.0, (count - itemsAtEnd()) * step());
}

void CarouselGeometry::place(double position, Places &places) const
{
    places.clear();
    if (!isValid())
        return;
    // Pulled over the start, the items lie further in and have less room (the source's
    // SliverConstraints.remainingPaintExtent)
    const double over = infinite ? 0.0 : std::max(0.0, -position);
    const double from = std::max(0.0, position);
    if (weights.isEmpty())
        placeFixed(from, viewport - over, places);
    else
        placeWeighted(from, viewport - over, places);
    if (over > 0.0) {
        for (Place &place : places)
            place.offset += over;
    }
}

void CarouselGeometry::placeFixed(double position, double room, Places &places) const
{
    const double full = extent();
    const int first = int(std::floor(wholeIfNear(position / full)));
    const int last = std::max(0, int(std::ceil(wholeIfNear((position + room) / full - 1.0))));
    // At least what is left for the last one, so that it changes smoothly (:864-870)
    const double least = std::min(full, std::max(std::fmod(room, full), shrinkExtent));
    for (int i = first; i <= last && has(i); ++i) {
        Place place { i, full * i - position, full };
        if (i == first) {
            // It gets shorter at the edge, and once it is as short as it may be it goes out
            // (:875-876, 917-922)
            place.extent = std::max(full * (i + 1) - position, least);
            place.offset = place.extent <= least ? full * (i + 1) - least - position : 0.0;
        } else if (i == last) {
            place.extent = std::clamp(position + room - full * i, least, full); // :881-887
        }
        places.append(place);
    }
}

void CarouselGeometry::placeWeighted(double position, double room, Places &places) const
{
    const double unit = this->unit();
    const double full = step();
    const double item = std::floor(wholeIfNear(position / full));
    const double gone = position - item * full; // _firstVisibleItemOffscreenExtent (:1190)
    const double left = full - gone; // _distanceToLeadingEdge (:1208)
    // Not larger than the smallest item at rest (:1156)
    const double smallest = *std::min_element(weights.cbegin(), weights.cend()) * unit;
    const double least = std::clamp(shrinkExtent, 0.0, smallest);
    // Numbers below 0 are room that is kept free, so that the first item can come to the largest
    // weight (:1163-1185)
    const int first = int(item) - (consumeMaxWeight ? smallerWeights() : 0);
    if (has(first))
        places.append({ first, left <= least ? left - least : 0.0, std::max(left, least) });
    double total = left;
    for (int i = first + 1; total < viewport - nothing && (infinite || i < count); ++i) {
        const int n = i - first;
        // From its weight to the one before it as the first item goes out (:1112-1122), and what
        // is left for one after them (:1129-1138)
        const double extent = n < weights.size()
                ? unit * (weights.at(n) + (weights.at(n - 1) - weights.at(n)) * gone / full)
                : std::max(room - total, least);
        if (has(i))
            places.append({ i, total, extent });
        total += extent;
    }
}

double CarouselGeometry::itemAt(double position) const
{
    return isValid() ? wholeIfNear(std::max(0.0, position) / step()) : 0.0;
}

int CarouselGeometry::itemOf(int number) const
{
    if (!infinite || count <= 0)
        return number;
    const int item = (number - base) % count;
    return item < 0 ? item + count : item;
}

double CarouselGeometry::rowAt(double position) const
{
    const double item = itemAt(position);
    const double whole = std::floor(item);
    return itemOf(int(whole)) + (item - whole);
}

int CarouselGeometry::leadingItem(double position) const
{
    int item = int(itemAt(position));
    if (consumeMaxWeight && !weights.isEmpty())
        item = std::max(item - smallerWeights(), 0);
    return itemOf(item);
}

double CarouselGeometry::positionOf(int item, double position) const
{
    if (!isValid())
        return 0.0;
    int first = std::clamp(item, 0, count - 1);
    if (!weights.isEmpty() && !consumeMaxWeight)
        first = std::max(first - smallerWeights(), 0);
    if (!infinite)
        return std::min(first * step(), maxPosition());
    const int next = int(std::ceil(itemAt(position)));
    const int way = first - itemOf(next);
    return (next + (way < 0 ? way + count : way)) * step();
}

double CarouselGeometry::positionToRestOn(double position, double velocity, double tolerance) const
{
    if (!isValid())
        return 0.0;
    double item = itemAt(position);
    if (velocity < -tolerance)
        item -= 0.5;
    else if (velocity > tolerance)
        item += 0.5;
    // The source goes to an item that is further than the end and is stopped there
    const double place = std::max(0.0, std::round(item) * step());
    return infinite ? place : std::min(place, maxPosition());
}

double CarouselGeometry::itemAfter(double item, const CarouselGeometry &before,
                                   const CarouselGeometry &after)
{
    if (before.weights.isEmpty() || after.weights.isEmpty())
        return item;
    if (!before.consumeMaxWeight)
        item += before.smallerWeights();
    if (!after.consumeMaxWeight)
        item -= after.smallerWeights();
    return std::max(0.0, item);
}

} // namespace Material3
