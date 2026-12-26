// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), see morph.h, and from the Dart SDK 3.13.7
// (https://github.com/dart-lang/sdk): the sort of its lists (sdk/lib/internal/sort.dart),
// by which the source orders the pairs of corners it maps.
// Copyright 2013 The Flutter Authors. Copyright 2011, the Dart project authors. Used under
// the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes
// are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: M is shapes/morph.dart, PM is shapes/polygon_measure.dart, FM is
// shapes/feature_mapping.dart, DM is shapes/double_mapping.dart, U is shapes/utils.dart; S is
// dart sdk 3.13.7: sdk/lib/internal/sort.dart.

// No fused operations, as in cubicbezier.cpp
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "morph.h"

#include "shapepoint_p.h"

#include <QtCore/qlogging.h>

#include <cmath>
#include <limits>
#include <vector>

namespace Material3 {

using namespace ShapeMath;

namespace {

// What the source throws for is noted here and makes the morph one without curves
struct Failure
{
    const char *message = nullptr;

    void fail(const char *text)
    {
        if (!message)
            message = text;
    }
    explicit operator bool() const { return message != nullptr; }
};

// Dart's double.compareTo
int compareDoubles(double a, double b)
{
    if (a < b)
        return -1;
    if (a > b)
        return 1;
    if (a == b) {
        if (a == 0.0) {
            const bool aIsNegative = std::signbit(a);
            const bool bIsNegative = std::signbit(b);
            if (aIsNegative == bIsNegative)
                return 0;
            return aIsNegative ? -1 : 1;
        }
        return 0;
    }
    if (std::isnan(a))
        return std::isnan(b) ? 0 : 1;
    return -1;
}

// The lengths of curves and where to cut one: the source's LengthMeasurer (PM:375-423),
// which takes a curve as three straight pieces
constexpr int segments = 3; // PM:381

// The progress along the curve at which its length reaches the threshold, and the length up
// to there (PM:393-422)
std::pair<double, double> closestProgressTo(const CubicBezier &cubic, double threshold)
{
    if (threshold <= 0.0)
        return { 0.0, 0.0 };

    double total = 0.0;
    double remainder = threshold;
    double prevX = cubic.anchor0X;
    double prevY = cubic.anchor0Y;

    for (int i = 1; i <= segments; ++i) {
        const double progress = double(i) / segments;
        const double x = cubic.pointAtX(progress);
        const double y = cubic.pointAtY(progress);
        const double dx = x - prevX;
        const double dy = y - prevY;
        const double segment = std::sqrt(dx * dx + dy * dy);

        if (segment >= remainder)
            return { progress - (1.0 - remainder / segment) / segments, threshold };

        remainder -= segment;
        total += segment;
        prevX = x;
        prevY = y;
    }

    return { 1.0, total };
}

double measureCubic(const CubicBezier &cubic) // PM:384-386
{
    return closestProgressTo(cubic, std::numeric_limits<double>::infinity()).second;
}

double findCubicCutPoint(const CubicBezier &cubic, double measure) // PM:389-391
{
    return closestProgressTo(cubic, measure).first;
}

// A curve with the part of its shape's outline that it is, from 0 to 1: the source's
// MeasuredCubic (PM:248-349)
struct MeasuredCubic
{
    MeasuredCubic(const CubicBezier &cubic, double startOutlineProgress,
                  double endOutlineProgress)
        : cubic(cubic)
        , measuredSize(measureCubic(cubic))
        , startOutlineProgress(startOutlineProgress)
        , endOutlineProgress(endOutlineProgress)
    {
    }

    std::pair<MeasuredCubic, MeasuredCubic> cutAtProgress(double cutOutlineProgress,
                                                          Failure &failure) const
    {
        // rounding may have put the cut just outside of this curve (PM:306-312)
        const double boundedCutOutlineProgress
                = clampDouble(cutOutlineProgress, startOutlineProgress, endOutlineProgress);
        const double outlineProgressSize = endOutlineProgress - startOutlineProgress;
        const double progressFromStart = boundedCutOutlineProgress - startOutlineProgress;

        const double relativeProgress = progressFromStart / outlineProgressSize; // PM:317-318
        const double t = findCubicCutPoint(cubic, relativeProgress * measuredSize);

        if (t < 0 || t > 1) { // PM:320-322
            failure.fail("the cut point of a curve is not between 0 and 1");
            return { *this, *this };
        }

        const auto [c1, c2] = cubic.split(t); // PM:326-340
        return { MeasuredCubic(c1, startOutlineProgress, boundedCutOutlineProgress),
                 MeasuredCubic(c2, boundedCutOutlineProgress, endOutlineProgress) };
    }

    CubicBezier cubic;
    double measuredSize;
    double startOutlineProgress;
    double endOutlineProgress;
};

// A corner of a shape with the progress along the outline at its middle: the source's
// ProgressableFeature (FM:16-25)
struct ProgressableFeature
{
    double progress;
    PolygonFeature feature;
};

// A shape as measured curves: the source's MeasuredPolygon (PM:18-235)
struct MeasuredPolygon
{
    // PM:19-52
    MeasuredPolygon(const QList<ProgressableFeature> &features, const QList<CubicBezier> &curves,
                    const QList<double> &outlineProgress, Failure &failure)
        : features(features)
    {
        double startOutlineProgress = 0.0;
        for (qsizetype i = 0; i < curves.size(); ++i) {
            // without the empty ones (PM:35)
            if ((outlineProgress[i + 1] - outlineProgress[i]) > distanceEpsilon) {
                cubics.append(
                        MeasuredCubic(curves[i], startOutlineProgress, outlineProgress[i + 1]));
                // the next one begins exactly where this one ends
                startOutlineProgress = outlineProgress[i + 1];
            }
        }
        if (cubics.isEmpty()) {
            failure.fail("a shape has no curve of a length");
            return;
        }
        // an empty one may have been dropped at the end (PM:50)
        cubics.last().endOutlineProgress = 1;
    }

    static MeasuredPolygon measure(const RoundedPolygon &polygon, Failure &failure) // PM:54-110
    {
        QList<CubicBezier> cubics;
        // the corners, each with the index of the curve in its middle
        QList<std::pair<PolygonFeature, qsizetype>> featureToCubic;

        const QList<PolygonFeature> polygonFeatures = polygon.features();
        for (const PolygonFeature &feature : polygonFeatures) {
            const qsizetype count = feature.cubics.size();
            for (qsizetype cubicIndex = 0; cubicIndex < count; ++cubicIndex) {
                if (feature.isCorner() && cubicIndex == count / 2)
                    featureToCubic.append({ feature, cubics.size() });
                cubics.append(feature.cubics[cubicIndex]);
            }
        }

        QList<double> measures(cubics.size() + 1, 0.0); // PM:71-80
        double totalMeasure = 0.0;
        for (qsizetype i = 0; i < cubics.size(); ++i) {
            const double measure = measureCubic(cubics[i]);
            if (measure < 0)
                failure.fail("the length of a curve is below zero");
            totalMeasure += measure;
            measures[i + 1] = totalMeasure;
        }

        QList<double> outlineProgress(measures.size(), 0.0); // PM:83-94
        if (totalMeasure < distanceEpsilon) {
            // nothing to divide by: the curves evenly along the outline
            for (qsizetype i = 0; i < measures.size(); ++i)
                outlineProgress[i] = double(i) / cubics.size();
        } else {
            for (qsizetype i = 0; i < measures.size(); ++i)
                outlineProgress[i] = measures[i] / totalMeasure;
        }

        QList<ProgressableFeature> features; // PM:97-103
        features.reserve(featureToCubic.size());
        for (const auto &[feature, ix] : std::as_const(featureToCubic)) {
            features.append({ positiveModulo((outlineProgress[ix] + outlineProgress[ix + 1]) / 2,
                                             1),
                              feature });
        }

        return MeasuredPolygon(features, cubics, outlineProgress, failure);
    }

    // The same outline begun at the cutting point (PM:156-234). The source also moves the
    // features, which nothing reads afterwards; they are left out here.
    MeasuredPolygon cutAndShift(double cuttingPoint, Failure &failure) const
    {
        if (cuttingPoint < 0 || cuttingPoint > 1) { // PM:157-159
            failure.fail("the cutting point is not between 0 and 1");
            return *this;
        }

        if (cuttingPoint < distanceEpsilon)
            return *this;

        // the curve to cut (PM:166-169)
        qsizetype targetIndex = -1;
        for (qsizetype i = 0; i < cubics.size(); ++i) {
            if (cuttingPoint >= cubics[i].startOutlineProgress
                && cuttingPoint <= cubics[i].endOutlineProgress) {
                targetIndex = i;
                break;
            }
        }
        if (targetIndex < 0) {
            failure.fail("no curve at the cutting point");
            return *this;
        }
        const MeasuredCubic &target = cubics[targetIndex];

        const auto [b1, b2] = target.cutAtProgress(cuttingPoint, failure); // PM:173

        // the second part of the cut curve, the curves after it and then those before it,
        // the first part (PM:180-184)
        QList<CubicBezier> retCubics { b2.cubic };
        const qsizetype count = cubics.size();
        for (qsizetype i = 1; i < count; ++i)
            retCubics.append(cubics[(i + targetIndex) % count].cubic);
        retCubics.append(b1.cubic);

        QList<double> retOutlineProgress(count + 2, 0.0); // PM:195-215
        for (qsizetype i = 0; i < count + 2; ++i) {
            if (i == 0) {
                retOutlineProgress[i] = 0;
            } else if (i == count + 1) {
                retOutlineProgress[i] = 1;
            } else {
                const qsizetype cubicIndex = (targetIndex + i - 1) % count;
                double progress
                        = positiveModulo(cubics[cubicIndex].endOutlineProgress - cuttingPoint, 1);
                // only the first may end at 0; for another one that is the end, 1, which
                // rounding has put before the cutting point (PM:206-211)
                if (i > 1 && progress == 0)
                    progress = 1;
                retOutlineProgress[i] = progress;
            }
        }

        return MeasuredPolygon({}, retCubics, retOutlineProgress, failure);
    }

    const MeasuredCubic *cubicAtOrNull(qsizetype index) const // PM:127-135
    {
        return index < 0 || index >= cubics.size() ? nullptr : &cubics[index];
    }

    QList<ProgressableFeature> features;
    QList<MeasuredCubic> cubics;
};

// DM:17-23
bool progressInRange(double progress, double progressFrom, double progressTo)
{
    if (progressTo >= progressFrom)
        return progress >= progressFrom && progress <= progressTo;
    return progress >= progressFrom || progress <= progressTo;
}

double progressDistance(double p1, double p2) // DM:153-156
{
    const double diff = std::abs(p1 - p2);
    return dartMin(diff, 1.0 - diff);
}

// The y of x along the pieces between the points (x, y), around the circle of 0..1
// (DM:30-60)
double linearMap(const QList<double> &xValues, const QList<double> &yValues, double x,
                 Failure &failure)
{
    const qsizetype count = xValues.size();
    qsizetype segmentStartIndex = -1;
    for (qsizetype i = 0; i < count; ++i) {
        if (progressInRange(x, xValues[i], xValues[(i + 1) % count])) {
            segmentStartIndex = i;
            break;
        }
    }

    if (segmentStartIndex == -1) { // DM:42-44
        failure.fail("no piece of the mapping holds a progress");
        return 0.0;
    }

    const qsizetype segmentEndIndex = (segmentStartIndex + 1) % count;
    const double segmentSizeX
            = positiveModulo(xValues[segmentEndIndex] - xValues[segmentStartIndex], 1);
    const double segmentSizeY
            = positiveModulo(yValues[segmentEndIndex] - yValues[segmentStartIndex], 1);
    const double positionInSegment = segmentSizeX < 0.001
            ? 0.5
            : positiveModulo(x - xValues[segmentStartIndex], 1) / segmentSizeX;

    return positiveModulo(yValues[segmentStartIndex] + segmentSizeY * positionInSegment, 1);
}

// DM:119-147
void validateProgress(const QList<double> &p, Failure &failure)
{
    if (p.isEmpty()) {
        failure.fail("a mapping is empty");
        return;
    }

    double prev = p.last();
    int wraps = 0;

    for (const double curr : p) {
        if (curr < 0 || curr >= 1)
            return failure.fail("a progress of the mapping is outside of its range");
        if (std::abs(progressDistance(curr, prev)) <= distanceEpsilon)
            return failure.fail("the mapping has a progress twice");
        if (curr < prev) {
            ++wraps;
            if (wraps > 1)
                return failure.fail("the mapping wraps more than once");
        }
        prev = curr;
    }
}

// From a progress along one shape to the progress along the other: the source's
// DoubleMapper (DM:85-112)
struct DoubleMapper
{
    DoubleMapper(const QList<std::pair<double, double>> &mappings, Failure &failure)
    {
        for (const auto &[source, target] : mappings) {
            sourceValues.append(source);
            targetValues.append(target);
        }
        validateProgress(sourceValues, failure);
        validateProgress(targetValues, failure);
    }

    double map(double x, Failure &failure) const
    {
        return linearMap(sourceValues, targetValues, x, failure);
    }
    double mapBack(double x, Failure &failure) const
    {
        return linearMap(targetValues, sourceValues, x, failure);
    }

    QList<double> sourceValues;
    QList<double> targetValues;
};

ShapePoint featureRepresentativePoint(const PolygonFeature &feature) // FM:210-215
{
    const double x = (feature.cubics.first().anchor0X + feature.cubics.last().anchor1X) / 2;
    const double y = (feature.cubics.first().anchor0Y + feature.cubics.last().anchor1Y) / 2;
    return { x, y };
}

// FM:197-205
double featureDistSquared(const PolygonFeature &f1, const PolygonFeature &f2)
{
    // a convex corner never goes to a concave one: as far as can be
    if (f1.isCorner() && f2.isCorner() && f1.isConvexCorner() != f2.isConvexCorner())
        return std::numeric_limits<double>::max();
    return (featureRepresentativePoint(f1) - featureRepresentativePoint(f2)).distanceSquared();
}

// A corner of each shape, by its place in the list of its shape's corners, with how far they
// are apart: the source's DistanceVertex (FM:29-41)
struct DistanceVertex
{
    double distance;
    qsizetype f1;
    qsizetype f2;
};

// The sort of Dart's lists, by the distance: an insertion sort up to 32 entries and a
// quicksort with two pivots above (S:13-311). The pairs of corners are tried in this order,
// and many have the same distance in shapes that repeat, so the order of the equal ones,
// which a sort is free in, has to be the source's. A line by line port; the names are the
// source's.
class DartSort
{
public:
    static void sort(std::vector<DistanceVertex> &a) { doSort(a, 0, int(a.size()) - 1); }

private:
    static constexpr int insertionSortThreshold = 32; // S:14

    static int compare(const DistanceVertex &a, const DistanceVertex &b) // FM:105
    {
        return compareDoubles(a.distance, b.distance);
    }

    static void doSort(std::vector<DistanceVertex> &a, int left, int right) // S:51-62
    {
        if ((right - left) <= insertionSortThreshold)
            insertionSort(a, left, right);
        else
            dualPivotQuicksort(a, left, right);
    }

    static void insertionSort(std::vector<DistanceVertex> &a, int left, int right) // S:64-79
    {
        for (int i = left + 1; i <= right; ++i) {
            const DistanceVertex el = a[i];
            int j = i;
            while ((j > left) && (compare(a[j - 1], el) > 0)) {
                a[j] = a[j - 1];
                --j;
            }
            a[j] = el;
        }
    }

    static void dualPivotQuicksort(std::vector<DistanceVertex> &a, int left, int right)
    {
        // S:81-311
        const int sixth = (right - left + 1) / 6;
        const int index1 = left + sixth;
        const int index5 = right - sixth;
        const int index3 = (left + right) / 2; // the midpoint
        const int index2 = index3 - sixth;
        const int index4 = index3 + sixth;

        DistanceVertex el1 = a[index1];
        DistanceVertex el2 = a[index2];
        DistanceVertex el3 = a[index3];
        DistanceVertex el4 = a[index4];
        DistanceVertex el5 = a[index5];

        // sort the five (a network)
        if (compare(el1, el2) > 0)
            std::swap(el1, el2);
        if (compare(el4, el5) > 0)
            std::swap(el4, el5);
        if (compare(el1, el3) > 0)
            std::swap(el1, el3);
        if (compare(el2, el3) > 0)
            std::swap(el2, el3);
        if (compare(el1, el4) > 0)
            std::swap(el1, el4);
        if (compare(el3, el4) > 0)
            std::swap(el3, el4);
        if (compare(el2, el5) > 0)
            std::swap(el2, el5);
        if (compare(el2, el3) > 0)
            std::swap(el2, el3);
        if (compare(el4, el5) > 0)
            std::swap(el4, el5);

        const DistanceVertex pivot1 = el2;
        const DistanceVertex pivot2 = el4;

        a[index1] = el1;
        a[index3] = el3;
        a[index5] = el5;

        a[index2] = a[left];
        a[index4] = a[right];

        int less = left + 1; // the first of the middle partition
        int great = right - 1; // the last of the middle partition

        const bool pivotsAreEqual = (compare(pivot1, pivot2) == 0);
        if (pivotsAreEqual) {
            const DistanceVertex pivot = pivot1;
            for (int k = less; k <= great; ++k) {
                const DistanceVertex ak = a[k];
                int comp = compare(ak, pivot);
                if (comp == 0)
                    continue;
                if (comp < 0) {
                    if (k != less) {
                        a[k] = a[less];
                        a[less] = ak;
                    }
                    ++less;
                } else {
                    while (true) {
                        comp = compare(a[great], pivot);
                        if (comp > 0) {
                            --great;
                            continue;
                        } else if (comp < 0) {
                            a[k] = a[less];
                            a[less++] = a[great];
                            a[great--] = ak;
                            break;
                        } else {
                            a[k] = a[great];
                            a[great--] = ak;
                            break;
                        }
                    }
                }
            }
        } else {
            for (int k = less; k <= great; ++k) {
                const DistanceVertex ak = a[k];
                const int compPivot1 = compare(ak, pivot1);
                if (compPivot1 < 0) {
                    if (k != less) {
                        a[k] = a[less];
                        a[less] = ak;
                    }
                    ++less;
                } else {
                    const int compPivot2 = compare(ak, pivot2);
                    if (compPivot2 > 0) {
                        while (true) {
                            int comp = compare(a[great], pivot2);
                            if (comp > 0) {
                                --great;
                                if (great < k)
                                    break;
                                continue;
                            } else {
                                comp = compare(a[great], pivot1);
                                if (comp < 0) {
                                    a[k] = a[less];
                                    a[less++] = a[great];
                                    a[great--] = ak;
                                } else {
                                    a[k] = a[great];
                                    a[great--] = ak;
                                }
                                break;
                            }
                        }
                    }
                }
            }
        }

        a[left] = a[less - 1];
        a[less - 1] = pivot1;
        a[right] = a[great + 1];
        a[great + 1] = pivot2;

        doSort(a, left, less - 2);
        doSort(a, great + 2, right);

        if (pivotsAreEqual)
            return;

        if (less < index1 && great > index5) {
            while (compare(a[less], pivot1) == 0)
                ++less;
            while (compare(a[great], pivot2) == 0)
                --great;

            for (int k = less; k <= great; ++k) {
                const DistanceVertex ak = a[k];
                const int compPivot1 = compare(ak, pivot1);
                if (compPivot1 == 0) {
                    if (k != less) {
                        a[k] = a[less];
                        a[less] = ak;
                    }
                    ++less;
                } else {
                    const int compPivot2 = compare(ak, pivot2);
                    if (compPivot2 == 0) {
                        while (true) {
                            int comp = compare(a[great], pivot2);
                            if (comp == 0) {
                                --great;
                                if (great < k)
                                    break;
                                continue;
                            } else {
                                comp = compare(a[great], pivot1);
                                if (comp < 0) {
                                    a[k] = a[less];
                                    a[less++] = a[great];
                                    a[great--] = ak;
                                } else {
                                    a[k] = a[great];
                                    a[great--] = ak;
                                }
                                break;
                            }
                        }
                    }
                }
            }
            doSort(a, less, great);
        } else {
            doSort(a, less, great);
        }
    }
};

// U:133-159, for the list of the mapping by its first numbers: the index of the value, or
// below zero where it would go
qsizetype binarySearchByFirst(const QList<std::pair<double, double>> &sortedList, double value)
{
    qsizetype min = 0;
    qsizetype max = sortedList.size();
    while (min < max) {
        const qsizetype mid = min + ((max - min) >> 1);
        const int comp = compareDoubles(sortedList[mid].first, value);
        if (comp == 0)
            return mid;
        if (comp < 0)
            min = mid + 1;
        else
            max = mid;
    }
    return -min - 1;
}

// Which corner of the first shape goes to which of the second, as pairs of their progresses
// in the order of the first: the nearest pairs first, none twice and none that would cross
// another (FM:90-189)
QList<std::pair<double, double>> doMapping(const QList<ProgressableFeature> &features1,
                                           const QList<ProgressableFeature> &features2)
{
    std::vector<DistanceVertex> distanceVertexList; // FM:94-105
    for (qsizetype i = 0; i < features1.size(); ++i) {
        for (qsizetype j = 0; j < features2.size(); ++j) {
            const double d = featureDistSquared(features1[i].feature, features2[j].feature);
            if (d != std::numeric_limits<double>::max())
                distanceVertexList.push_back({ d, i, j });
        }
    }
    DartSort::sort(distanceVertexList);

    // the source's _MappingHelper (FM:129-189)
    QList<std::pair<double, double>> mapping;
    QList<bool> usedF1(features1.size(), false);
    QList<bool> usedF2(features2.size(), false);

    for (const DistanceVertex &d : distanceVertexList) {
        const ProgressableFeature &f1 = features1[d.f1];
        const ProgressableFeature &f2 = features2[d.f2];
        // no corner twice (FM:141-143)
        if (usedF1[d.f1] || usedF2[d.f2])
            continue;

        // two corners at the very same progress: the first one has the place (FM:146-158)
        const qsizetype index = binarySearchByFirst(mapping, f1.progress);
        if (index >= 0)
            continue;

        const qsizetype insertionIndex = -index - 1;
        const qsizetype n = mapping.size();

        if (n >= 1) { // FM:164-182
            const auto [before1, before2] = mapping[(insertionIndex + n - 1) % n];
            const auto [after1, after2] = mapping[insertionIndex % n];

            // not too near to another one
            if (progressDistance(f1.progress, before1) <= distanceEpsilon
                || progressDistance(f1.progress, after1) <= distanceEpsilon
                || progressDistance(f2.progress, before2) <= distanceEpsilon
                || progressDistance(f2.progress, after2) <= distanceEpsilon) {
                continue;
            }

            // and no crossing
            if (n > 1 && !progressInRange(f2.progress, before2, after2))
                continue;
        }

        mapping.insert(insertionIndex, { f1.progress, f2.progress }); // FM:185-187
        usedF1[d.f1] = true;
        usedF2[d.f2] = true;
    }

    // a mapping needs two pairs (FM:113-126)
    if (mapping.isEmpty())
        return { { 0.0, 0.0 }, { 0.5, 0.5 } };

    if (mapping.size() == 1) {
        const auto [f1, f2] = mapping.first();
        return { { f1, f2 }, { dartModulo(f1 + 0.5, 1), dartModulo(f2 + 0.5, 1) } };
    }

    return mapping;
}

// FM:45-70
DoubleMapper featureMapper(const QList<ProgressableFeature> &features1,
                           const QList<ProgressableFeature> &features2, Failure &failure)
{
    // only the corners
    const auto corners = [](const QList<ProgressableFeature> &features) {
        QList<ProgressableFeature> filtered;
        for (const ProgressableFeature &feature : features) {
            if (feature.feature.isCorner())
                filtered.append(feature);
        }
        return filtered;
    };
    return DoubleMapper(doMapping(corners(features1), corners(features2)), failure);
}

// The curves of two shapes that belong together (M:68-143)
QList<std::pair<CubicBezier, CubicBezier>> match(const RoundedPolygon &p1,
                                                 const RoundedPolygon &p2, Failure &failure)
{
    const MeasuredPolygon measuredPolygon1 = MeasuredPolygon::measure(p1, failure); // M:71-72
    const MeasuredPolygon measuredPolygon2 = MeasuredPolygon::measure(p2, failure);
    if (failure)
        return {};

    // the corners of both, each with the progress at its middle, mapped to each other
    // (M:78-85)
    const DoubleMapper doubleMapper
            = featureMapper(measuredPolygon1.features, measuredPolygon2.features, failure);
    if (failure)
        return {};

    // where on the second shape the start of the first one lies (M:88), and the second
    // shape begun there (M:97-98)
    const double polygon2CutPoint = doubleMapper.map(0, failure);
    const MeasuredPolygon &bs1 = measuredPolygon1;
    const MeasuredPolygon bs2 = measuredPolygon2.cutAndShift(polygon2CutPoint, failure);
    if (failure)
        return {};

    QList<std::pair<CubicBezier, CubicBezier>> ret; // M:105-138
    qsizetype i1 = 0;
    qsizetype i2 = 0;
    std::optional<MeasuredCubic> b1;
    std::optional<MeasuredCubic> b2;
    const auto next = [](const MeasuredPolygon &polygon, qsizetype &index) {
        const MeasuredCubic *cubic = polygon.cubicAtOrNull(index++);
        return cubic ? std::optional<MeasuredCubic>(*cubic) : std::nullopt;
    };
    b1 = next(bs1, i1);
    b2 = next(bs2, i2);
    while (b1 && b2) {
        // where each of the two curves ends, as progress along the first shape
        const double b1a = (i1 == bs1.cubics.size()) ? 1.0 : b1->endOutlineProgress;
        const double b2a = (i2 == bs2.cubics.size())
                ? 1.0
                : doubleMapper.mapBack(
                          positiveModulo(b2->endOutlineProgress + polygon2CutPoint, 1), failure);
        const double minb = dartMin(b1a, b2a);
        // the one that ends first ends there; the other one, unless it ends about there
        // too, is cut
        std::optional<MeasuredCubic> seg1;
        std::optional<MeasuredCubic> newb1;
        if (b1a > minb + angleEpsilon) {
            const auto [first, second] = b1->cutAtProgress(minb, failure);
            seg1 = first;
            newb1 = second;
        } else {
            seg1 = b1;
            newb1 = next(bs1, i1);
        }

        std::optional<MeasuredCubic> seg2;
        std::optional<MeasuredCubic> newb2;
        if (b2a > minb + angleEpsilon) {
            const auto [first, second] = b2->cutAtProgress(
                    positiveModulo(doubleMapper.map(minb, failure) - polygon2CutPoint, 1),
                    failure);
            seg2 = first;
            newb2 = second;
        } else {
            seg2 = b2;
            newb2 = next(bs2, i2);
        }
        if (failure)
            return {};

        ret.append({ seg1->cubic, seg2->cubic });
        b1 = newb1;
        b2 = newb2;
    }

    return ret;
}

} // namespace

Morph::Morph(const RoundedPolygon &start, const RoundedPolygon &end)
    : m_start(start)
    , m_end(end)
{
    Failure failure;
    m_morphMatch = match(start, end, failure);
    // match() gives no curves then
    if (failure)
        qWarning("Material3: Morph: %s", failure.message);
}

QList<CubicBezier> Morph::toCubics(double progress) const
{
    const qsizetype matchCount = m_morphMatch.size();
    QList<CubicBezier> result;
    if (matchCount == 0)
        return result;

    // one curve for each pair; the last one ends on the very point the first begins at
    // (M:184-207)
    const auto &[firstFrom, firstTo] = m_morphMatch[0];
    const double firstAnchor0X = lerp(firstFrom.anchor0X, firstTo.anchor0X, progress);
    const double firstAnchor0Y = lerp(firstFrom.anchor0Y, firstTo.anchor0Y, progress);

    result.reserve(matchCount);
    for (qsizetype i = 0; i < matchCount; ++i) {
        const auto &[from, to] = m_morphMatch[i];
        const bool isLast = i == matchCount - 1;
        result.append({ lerp(from.anchor0X, to.anchor0X, progress),
                        lerp(from.anchor0Y, to.anchor0Y, progress),
                        lerp(from.control0X, to.control0X, progress),
                        lerp(from.control0Y, to.control0Y, progress),
                        lerp(from.control1X, to.control1X, progress),
                        lerp(from.control1Y, to.control1Y, progress),
                        isLast ? firstAnchor0X : lerp(from.anchor1X, to.anchor1X, progress),
                        isLast ? firstAnchor0Y : lerp(from.anchor1Y, to.anchor1Y, progress) });
    }
    return result;
}

ShapeBounds Morph::calculateBounds() const
{
    return m_start.calculateBounds().expandedToInclude(m_end.calculateBounds());
}

ShapeBounds Morph::calculateApproximateBounds() const
{
    return m_start.calculateApproximateBounds().expandedToInclude(
            m_end.calculateApproximateBounds());
}

ShapeBounds Morph::calculateMaxBounds() const
{
    return m_start.calculateMaxBounds().expandedToInclude(m_end.calculateMaxBounds());
}

} // namespace Material3
