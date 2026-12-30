// SPDX-License-Identifier: BSD-3-Clause
// Derived from Google's material-color-utilities, the Dart package material_color_utilities
// 0.13.0 (https://github.com/material-foundation/material-color-utilities), and from the Dart SDK
// 3.13.7 (https://github.com/dart-lang/sdk), see colorquantizer.h.
// Copyright 2021 Google LLC. Used under the Apache License, Version 2.0. Copyright 2012, the
// Dart project authors. Used under the BSD 3-Clause License. See THIRD_PARTY_NOTICES.md for
// both. The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: W is material_color_utilities 0.13.0: lib/quantize/quantizer_wu.dart, K is
// lib/quantize/quantizer_wsmeans.dart of the same package, R is dart sdk 3.13.7:
// sdk/lib/_internal/vm/lib/math_patch.dart.

// No fused operations, as in spring/springsimulation.cpp: a distance that rounds otherwise can
// put a pixel to another color
#if defined(__clang__)
#  pragma STDC FP_CONTRACT OFF
#elif defined(__GNUC__)
#  pragma GCC optimize("fp-contract=off")
#elif defined(_MSC_VER)
#  pragma fp_contract(off)
#endif

#include "colorquantizer.h"

// The color space of the distances: upstream's C++ and Dart have the same arithmetic there
#include "cpp/quantize/lab.h"

#include <QtCore/QHash>

#include <algorithm>
#include <cmath>
#include <vector>

namespace Material3 {

using material_color_utilities::IntFromLab;
using material_color_utilities::Lab;
using material_color_utilities::LabFromInt;

DartRandom::DartRandom(qint64 seed)
{
    // R:257-269. Unsigned, as Dart's integers wrap around and >>> shifts zeros in.
    quint64 n = quint64(seed);
    n = ~n + (n << 21);
    n = n ^ (n >> 24);
    n = n * 265;
    n = n ^ (n >> 14);
    n = n * 21;
    n = n ^ (n >> 28);
    n = n + (n << 31);
    m_state = n == 0 ? 0x5a17 : n;
    for (int i = 0; i < 4; ++i) // R:181-186
        nextState();
}

void DartRandom::nextState() // R:201-206
{
    const quint64 a = 0xffffda61;
    m_state = a * (m_state & 0xFFFFFFFF) + (m_state >> 32);
}

qint64 DartRandom::nextInt(qint64 max) // R:208-233
{
    const qint64 limit = qint64(1) << 32;
    Q_ASSERT(max > 0 && max <= limit);
    if ((max & -max) == max) {
        nextState();
        return qint64(m_state & 0xFFFFFFFF) & (max - 1);
    }
    qint64 number;
    qint64 result;
    do {
        nextState();
        number = qint64(m_state & 0xFFFFFFFF);
        result = number % max;
    } while (number - result + max > limit);
    return result;
}

namespace {

// The cube of all colors with 5 of the 8 bits of a channel, and an empty layer at 0 (W:37-40)
constexpr int indexBits = 5;
constexpr int maxIndex = 32;
constexpr int sideLength = 33;
constexpr int totalSize = 35937;

using Moments = std::vector<qint64>;

int cubeIndex(int r, int g, int b) // W:52-59
{
    return (r << (indexBits * 2)) + (r << (indexBits + 1)) + (g << indexBits) + r + g + b;
}

struct Box // W:417-435
{
    int r0 = 0;
    int r1 = 0;
    int g0 = 0;
    int g1 = 0;
    int b0 = 0;
    int b1 = 0;
    int vol = 0;
};

enum class Direction { Red, Green, Blue };

struct Cut
{
    int location; // below 0: there is none
    double maximum;
};

qint64 volume(const Box &cube, const Moments &moment) // W:343-352
{
    return moment[cubeIndex(cube.r1, cube.g1, cube.b1)]
            - moment[cubeIndex(cube.r1, cube.g1, cube.b0)]
            - moment[cubeIndex(cube.r1, cube.g0, cube.b1)]
            + moment[cubeIndex(cube.r1, cube.g0, cube.b0)]
            - moment[cubeIndex(cube.r0, cube.g1, cube.b1)]
            + moment[cubeIndex(cube.r0, cube.g1, cube.b0)]
            + moment[cubeIndex(cube.r0, cube.g0, cube.b1)]
            - moment[cubeIndex(cube.r0, cube.g0, cube.b0)];
}

qint64 bottom(const Box &cube, Direction direction, const Moments &moment) // W:354-372
{
    switch (direction) {
    case Direction::Red:
        return -moment[cubeIndex(cube.r0, cube.g1, cube.b1)]
                + moment[cubeIndex(cube.r0, cube.g1, cube.b0)]
                + moment[cubeIndex(cube.r0, cube.g0, cube.b1)]
                - moment[cubeIndex(cube.r0, cube.g0, cube.b0)];
    case Direction::Green:
        return -moment[cubeIndex(cube.r1, cube.g0, cube.b1)]
                + moment[cubeIndex(cube.r1, cube.g0, cube.b0)]
                + moment[cubeIndex(cube.r0, cube.g0, cube.b1)]
                - moment[cubeIndex(cube.r0, cube.g0, cube.b0)];
    case Direction::Blue:
        return -moment[cubeIndex(cube.r1, cube.g1, cube.b0)]
                + moment[cubeIndex(cube.r1, cube.g0, cube.b0)]
                + moment[cubeIndex(cube.r0, cube.g1, cube.b0)]
                - moment[cubeIndex(cube.r0, cube.g0, cube.b0)];
    }
    Q_UNREACHABLE_RETURN(0);
}

// W:374-400
qint64 top(const Box &cube, Direction direction, int position, const Moments &moment)
{
    switch (direction) {
    case Direction::Red:
        return moment[cubeIndex(position, cube.g1, cube.b1)]
                - moment[cubeIndex(position, cube.g1, cube.b0)]
                - moment[cubeIndex(position, cube.g0, cube.b1)]
                + moment[cubeIndex(position, cube.g0, cube.b0)];
    case Direction::Green:
        return moment[cubeIndex(cube.r1, position, cube.b1)]
                - moment[cubeIndex(cube.r1, position, cube.b0)]
                - moment[cubeIndex(cube.r0, position, cube.b1)]
                + moment[cubeIndex(cube.r0, position, cube.b0)];
    case Direction::Blue:
        return moment[cubeIndex(cube.r1, cube.g1, position)]
                - moment[cubeIndex(cube.r1, cube.g0, position)]
                - moment[cubeIndex(cube.r0, cube.g1, position)]
                + moment[cubeIndex(cube.r0, cube.g0, position)];
    }
    Q_UNREACHABLE_RETURN(0);
}

// The source's QuantizerWu. The sums and the squares are whole numbers as in the source, far
// below 2^53 for the pixels of a scaled image: only the divisions round.
class WuQuantizer
{
public:
    explicit WuQuantizer(const QList<QRgb> &pixels);

    QList<QRgb> quantize(int colorCount);

private:
    void computeMoments();
    int createBoxes(int maxColorCount);
    QList<QRgb> createResult(int colorCount) const;
    double variance(const Box &cube) const;
    bool cut(Box &one, Box &two) const;
    Cut maximize(const Box &cube, Direction direction, int first, int last, qint64 wholeR,
                 qint64 wholeG, qint64 wholeB, qint64 wholeW) const;

    Moments m_weights = Moments(totalSize, 0);
    Moments m_momentsR = Moments(totalSize, 0);
    Moments m_momentsG = Moments(totalSize, 0);
    Moments m_momentsB = Moments(totalSize, 0);
    std::vector<double> m_moments = std::vector<double>(totalSize, 0.0);
    std::vector<Box> m_cubes;
};

// constructHistogram (W:61-84), pixel by pixel instead of color by color: sums of whole numbers
WuQuantizer::WuQuantizer(const QList<QRgb> &pixels)
{
    for (const QRgb pixel : pixels) {
        if (qAlpha(pixel) < 255)
            continue; // material_color_utilities 0.13.0: lib/quantize/quantizer_map.dart:24
        const int red = qRed(pixel);
        const int green = qGreen(pixel);
        const int blue = qBlue(pixel);
        const int bitsToRemove = 8 - indexBits;
        const int index = cubeIndex((red >> bitsToRemove) + 1, (green >> bitsToRemove) + 1,
                                    (blue >> bitsToRemove) + 1);
        m_weights[index] += 1;
        m_momentsR[index] += red;
        m_momentsG[index] += green;
        m_momentsB[index] += blue;
        m_moments[index] += (red * red) + (green * green) + (blue * blue);
    }
}

QList<QRgb> WuQuantizer::quantize(int colorCount) // W:43-50
{
    computeMoments();
    return createResult(createBoxes(colorCount));
}

void WuQuantizer::computeMoments() // W:86-122
{
    for (int r = 1; r < sideLength; ++r) {
        qint64 area[sideLength] = {};
        qint64 areaR[sideLength] = {};
        qint64 areaG[sideLength] = {};
        qint64 areaB[sideLength] = {};
        double area2[sideLength] = {};
        for (int g = 1; g < sideLength; ++g) {
            qint64 line = 0;
            qint64 lineR = 0;
            qint64 lineG = 0;
            qint64 lineB = 0;
            double line2 = 0.0;
            for (int b = 1; b < sideLength; ++b) {
                const int index = cubeIndex(r, g, b);
                line += m_weights[index];
                lineR += m_momentsR[index];
                lineG += m_momentsG[index];
                lineB += m_momentsB[index];
                line2 += m_moments[index];

                area[b] += line;
                areaR[b] += lineR;
                areaG[b] += lineG;
                areaB[b] += lineB;
                area2[b] += line2;

                const int previousIndex = cubeIndex(r - 1, g, b);
                m_weights[index] = m_weights[previousIndex] + area[b];
                m_momentsR[index] = m_momentsR[previousIndex] + areaR[b];
                m_momentsG[index] = m_momentsG[previousIndex] + areaG[b];
                m_momentsB[index] = m_momentsB[previousIndex] + areaB[b];
                m_moments[index] = m_moments[previousIndex] + area2[b];
            }
        }
    }
}

int WuQuantizer::createBoxes(int maxColorCount) // W:124-171
{
    m_cubes.assign(maxColorCount, Box());
    m_cubes[0].r1 = maxIndex;
    m_cubes[0].g1 = maxIndex;
    m_cubes[0].b1 = maxIndex;

    std::vector<double> volumeVariance(maxColorCount, 0.0);
    int next = 0;
    int generatedColorCount = maxColorCount;
    for (int i = 1; i < maxColorCount; ++i) {
        if (cut(m_cubes[next], m_cubes[i])) {
            volumeVariance[next] = m_cubes[next].vol > 1 ? variance(m_cubes[next]) : 0.0;
            volumeVariance[i] = m_cubes[i].vol > 1 ? variance(m_cubes[i]) : 0.0;
        } else {
            volumeVariance[next] = 0.0;
            --i;
        }

        next = 0;
        double temp = volumeVariance[0];
        for (int j = 1; j <= i; ++j) {
            if (volumeVariance[j] > temp) {
                temp = volumeVariance[j];
                next = j;
            }
        }
        if (temp <= 0.0) {
            generatedColorCount = i + 1;
            break;
        }
    }
    return generatedColorCount;
}

QList<QRgb> WuQuantizer::createResult(int colorCount) const // W:173-187
{
    QList<QRgb> colors;
    for (int i = 0; i < colorCount; ++i) {
        const Box &cube = m_cubes[i];
        const qint64 weight = volume(cube, m_weights);
        if (weight <= 0)
            continue;
        // the mean of the box, rounded; upstream's C++ cuts the fraction off
        const auto mean = [&cube, weight](const Moments &moments) {
            return int(std::lround(double(volume(cube, moments)) / double(weight)));
        };
        const QRgb color = qRgb(mean(m_momentsR), mean(m_momentsG), mean(m_momentsB));
        // the keys of a Map, in the order they come (W:49)
        if (!colors.contains(color))
            colors.append(color);
    }
    return colors;
}

double WuQuantizer::variance(const Box &cube) const // W:189-206
{
    const qint64 dr = volume(cube, m_momentsR);
    const qint64 dg = volume(cube, m_momentsG);
    const qint64 db = volume(cube, m_momentsB);
    const double xx = m_moments[cubeIndex(cube.r1, cube.g1, cube.b1)]
            - m_moments[cubeIndex(cube.r1, cube.g1, cube.b0)]
            - m_moments[cubeIndex(cube.r1, cube.g0, cube.b1)]
            + m_moments[cubeIndex(cube.r1, cube.g0, cube.b0)]
            - m_moments[cubeIndex(cube.r0, cube.g1, cube.b1)]
            + m_moments[cubeIndex(cube.r0, cube.g1, cube.b0)]
            + m_moments[cubeIndex(cube.r0, cube.g0, cube.b1)]
            - m_moments[cubeIndex(cube.r0, cube.g0, cube.b0)];
    const qint64 hypotenuse = dr * dr + dg * dg + db * db;
    return xx - double(hypotenuse) / double(volume(cube, m_weights));
}

bool WuQuantizer::cut(Box &one, Box &two) const // W:208-288
{
    const qint64 wholeR = volume(one, m_momentsR);
    const qint64 wholeG = volume(one, m_momentsG);
    const qint64 wholeB = volume(one, m_momentsB);
    const qint64 wholeW = volume(one, m_weights);

    const Cut red = maximize(one, Direction::Red, one.r0 + 1, one.r1, wholeR, wholeG, wholeB,
                             wholeW);
    const Cut green = maximize(one, Direction::Green, one.g0 + 1, one.g1, wholeR, wholeG,
                               wholeB, wholeW);
    const Cut blue = maximize(one, Direction::Blue, one.b0 + 1, one.b1, wholeR, wholeG, wholeB,
                              wholeW);

    Direction direction = Direction::Blue;
    if (red.maximum >= green.maximum && red.maximum >= blue.maximum) {
        direction = Direction::Red;
        if (red.location < 0)
            return false;
    } else if (green.maximum >= red.maximum && green.maximum >= blue.maximum) {
        direction = Direction::Green;
    }

    two.r1 = one.r1;
    two.g1 = one.g1;
    two.b1 = one.b1;
    two.r0 = one.r0;
    two.g0 = one.g0;
    two.b0 = one.b0;
    switch (direction) {
    case Direction::Red:
        one.r1 = red.location;
        two.r0 = one.r1;
        break;
    case Direction::Green:
        one.g1 = green.location;
        two.g0 = one.g1;
        break;
    case Direction::Blue:
        one.b1 = blue.location;
        two.b0 = one.b1;
        break;
    }

    one.vol = (one.r1 - one.r0) * (one.g1 - one.g0) * (one.b1 - one.b0);
    two.vol = (two.r1 - two.r0) * (two.g1 - two.g0) * (two.b1 - two.b0);
    return true;
}

Cut WuQuantizer::maximize(const Box &cube, Direction direction, int first, int last,
                          qint64 wholeR, qint64 wholeG, qint64 wholeB,
                          qint64 wholeW) const // W:290-341
{
    const qint64 bottomR = bottom(cube, direction, m_momentsR);
    const qint64 bottomG = bottom(cube, direction, m_momentsG);
    const qint64 bottomB = bottom(cube, direction, m_momentsB);
    const qint64 bottomW = bottom(cube, direction, m_weights);

    Cut best { -1, 0.0 };
    for (int i = first; i < last; ++i) {
        qint64 halfR = bottomR + top(cube, direction, i, m_momentsR);
        qint64 halfG = bottomG + top(cube, direction, i, m_momentsG);
        qint64 halfB = bottomB + top(cube, direction, i, m_momentsB);
        qint64 halfW = bottomW + top(cube, direction, i, m_weights);
        if (halfW == 0)
            continue;
        double temp = double(halfR * halfR + halfG * halfG + halfB * halfB) / double(halfW);

        halfR = wholeR - halfR;
        halfG = wholeG - halfG;
        halfB = wholeB - halfB;
        halfW = wholeW - halfW;
        if (halfW == 0)
            continue;
        temp += double(halfR * halfR + halfG * halfG + halfB * halfB) / double(halfW);

        if (temp > best.maximum)
            best = { i, temp };
    }
    return best;
}

// material_color_utilities 0.13.0: lib/quantize/src/point_provider_lab.dart:32-44
double squaredDistance(const Lab &one, const Lab &two)
{
    const double dL = one.l - two.l;
    const double dA = one.a - two.a;
    const double dB = one.b - two.b;
    return dL * dL + dA * dA + dB * dB;
}

// The source's QuantizerWsmeans (K:48-275), without what it hands out besides (a map from each
// pixel to its color)
QList<ColorCount> quantizeWsmeans(const QList<QRgb> &pixels, int maxColors,
                                  const QList<QRgb> &startingClusters)
{
    constexpr int maxIterations = 5; // K:53

    // the different pixels in the order they come, and how often each does (K:56-78)
    QHash<QRgb, int> pointOfPixel;
    std::vector<Lab> points;
    std::vector<int> counts;
    for (const QRgb pixel : pixels) {
        const auto known = pointOfPixel.constFind(pixel);
        if (known != pointOfPixel.cend()) {
            ++counts[*known];
            continue;
        }
        pointOfPixel.insert(pixel, int(points.size()));
        points.push_back(LabFromInt(pixel));
        counts.push_back(1);
    }
    const int pointCount = int(points.size());
    const int clusterCount = std::min(maxColors, pointCount); // K:80

    std::vector<Lab> clusters;
    clusters.reserve(clusterCount);
    for (const QRgb color : startingClusters)
        clusters.push_back(LabFromInt(color));
    const int additionalClustersNeeded = clusterCount - int(clusters.size()); // K:84-115
    if (additionalClustersNeeded > 0) {
        DartRandom random(0x42688); // K:86
        QList<int> indices;
        for (int i = 0; i < additionalClustersNeeded; ++i) {
            int index = int(random.nextInt(pointCount));
            while (indices.contains(index))
                index = int(random.nextInt(pointCount));
            indices.append(index);
        }
        for (const int index : std::as_const(indices))
            clusters.push_back(points[index]);
    }

    std::vector<int> clusterIndices(pointCount); // K:119-122
    for (int i = 0; i < pointCount; ++i)
        clusterIndices[i] = i % clusterCount;

    // Of each cluster the distances to all of them, sorted (K:128-137). The source sorts them with
    // the clusters they lead to and then reads the distance of place j as the one of cluster j
    // (K:181), so only the distances matter. It also keeps them from round to round and writes
    // all but the one of a cluster to itself anew: at that place lies what the last sort put
    // there. Both decide which clusters a pixel is held against, and are kept.
    std::vector<std::vector<double>> distances(clusterCount,
                                               std::vector<double>(clusterCount, 0.0));

    std::vector<qint64> pixelCountSums(clusterCount, 0);
    for (int iteration = 0; iteration < maxIterations; ++iteration) { // K:137-229
        for (int i = 0; i < clusterCount; ++i) {
            for (int j = i + 1; j < clusterCount; ++j) {
                const double distance = squaredDistance(clusters[i], clusters[j]);
                distances[j][i] = distance;
                distances[i][j] = distance;
            }
            std::sort(distances[i].begin(), distances[i].end());
        }

        int pointsMoved = 0;
        for (int i = 0; i < pointCount; ++i) { // K:173-195
            const Lab &point = points[i];
            const int previousClusterIndex = clusterIndices[i];
            const double previousDistance
                    = squaredDistance(point, clusters[previousClusterIndex]);
            const std::vector<double> &clusterDistances = distances[previousClusterIndex];
            double minimumDistance = previousDistance;
            int newClusterIndex = -1;
            for (int j = 0; j < clusterCount; ++j) {
                if (clusterDistances[j] >= 4 * previousDistance)
                    continue;
                const double distance = squaredDistance(point, clusters[j]);
                if (distance < minimumDistance) {
                    minimumDistance = distance;
                    newClusterIndex = j;
                }
            }
            if (newClusterIndex != -1) {
                ++pointsMoved;
                clusterIndices[i] = newClusterIndex;
            }
        }
        if (pointsMoved == 0 && iteration > 0) // K:197-200
            break;

        // the mean of the pixels of each cluster (K:203-228)
        std::vector<Lab> sums(clusterCount);
        std::fill(pixelCountSums.begin(), pixelCountSums.end(), 0);
        for (int i = 0; i < pointCount; ++i) {
            const int clusterIndex = clusterIndices[i];
            const double count = counts[i];
            pixelCountSums[clusterIndex] += counts[i];
            sums[clusterIndex].l += points[i].l * count;
            sums[clusterIndex].a += points[i].a * count;
            sums[clusterIndex].b += points[i].b * count;
        }
        for (int i = 0; i < clusterCount; ++i) {
            if (pixelCountSums[i] == 0) {
                clusters[i] = Lab();
                continue;
            }
            const double count = double(pixelCountSums[i]);
            clusters[i] = { sums[i].l / count, sums[i].a / count, sums[i].b / count };
        }
    }

    QList<ColorCount> result; // K:232-248
    for (int i = 0; i < clusterCount; ++i) {
        if (pixelCountSums[i] == 0)
            continue;
        const QRgb color = IntFromLab(clusters[i]);
        const bool known = std::any_of(result.cbegin(), result.cend(),
                                       [color](const ColorCount &c) { return c.color == color; });
        if (!known)
            result.append({ color, int(pixelCountSums[i]) });
    }
    return result;
}

} // namespace

QList<QRgb> quantizeWu(const QList<QRgb> &pixels, int colorCount)
{
    return WuQuantizer(pixels).quantize(colorCount);
}

// material_color_utilities 0.13.0: lib/quantize/quantizer_celebi.dart:22-36
QList<ColorCount> quantizeCelebi(const QList<QRgb> &pixels, int colorCount)
{
    return quantizeWsmeans(pixels, colorCount, quantizeWu(pixels, colorCount));
}

} // namespace Material3
