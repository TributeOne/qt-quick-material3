// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the two slivers of its CarouselView, its
// CarouselScrollPhysics, _CarouselPosition and CarouselController (carousel.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// A line number without a file is one of carousel.dart, as in "(:867)".

#pragma once

#include <QtCore/QList>
#include <QtCore/QVarLengthArray>

namespace Material3 {

// Where the items of a CarouselView lie for a scroll position, as a function of it: no item and
// no window. All lengths run from the carousel's leading edge along its axis; right to left and
// reverse are not known here.
//
// Either every item has the extent itemExtent, and only the first and the last one seen are
// shorter (_SliverFixedExtentCarousel), or as many items as there are weights are seen at rest,
// each as long as its weight says (_SliverWeightedCarousel). One step is the way from one
// item to the next: the extent, or that of the first weight.
//
// The number of an item goes on without an end in an infinite carousel; itemOf() is its place in
// the list.
class CarouselGeometry
{
public:
    // An item that is seen. offset counts from the edge of the view, negative for one that is on
    // its way out.
    struct Place
    {
        int number;
        double offset;
        double extent;
    };
    using Places = QVarLengthArray<Place, 16>;

    // The length of the view along the axis
    double viewport = 0.0;
    int count = 0;
    bool infinite = false;
    // Used without weights, and not longer than the view (:750)
    double itemExtent = 0.0;
    QList<int> weights;
    double shrinkExtent = 0.0;
    bool consumeMaxWeight = true;
    // The number of an infinite carousel's item that is the first of the list, or a whole number of
    // lists from it
    int base = 0;

    bool operator==(const CarouselGeometry &other) const;
    bool operator!=(const CarouselGeometry &other) const { return !(*this == other); }

    // Whether there is anything to show
    bool isValid() const;
    double step() const;
    // How many weights there are before the first of the largest ones (:1168-1174)
    int smallerWeights() const { return smallerWeights(weights); }
    // How many of the last items are never passed: those on the first largest weight and after it
    // at the end
    int itemsAtEnd() const;
    static int smallerWeights(const QList<int> &weights);

    // The largest scroll position; for an infinite carousel there is none, and it is not asked
    double maxPosition() const;
    // The way after which an infinite carousel looks the same again (_getCycleLengthInPixels(),
    // :1860)
    double cycle() const { return count * step(); }

    // Fills in the items that are seen, in their order. A position below 0 or above the maximum
    // is one pulled over an end.
    void place(double position, Places &places) const;

    // The scroll position in steps, whole where it is next to a whole one (getItemFromPixels(),
    // :1781)
    double itemAt(double position) const;
    // _CarouselPosition.leadingItem (:1734)
    int leadingItem(double position) const;
    int itemOf(int number) const;
    // itemAt() counted from the first item of the list
    double rowAt(double position) const;

    // The position that shows an item, for animateToItem() (_getTargetOffset(), :2010); in an
    // infinite carousel the next one at or after position (_adjustForInfiniteCycle(), :2047)
    double positionOf(int item, double position) const;
    // The position to come to rest on, from one between two items and the velocity there
    // (CarouselScrollPhysics._getTargetPixels(), :1529). tolerance: the velocity from which on
    // the scroll has a direction.
    double positionToRestOn(double position, double velocity, double tolerance) const;

    // What itemAt() becomes when the weights or consumeMaxWeight change and the item on the
    // largest weight stays there (updateLeadingItem(), :1755)
    static double itemAfter(double item, const CarouselGeometry &before,
                            const CarouselGeometry &after);

private:
    void placeFixed(double position, double room, Places &places) const;
    void placeWeighted(double position, double room, Places &places) const;
    bool has(int number) const { return infinite || (number >= 0 && number < count); }
    double extent() const;
    double unit() const;
};

} // namespace Material3
