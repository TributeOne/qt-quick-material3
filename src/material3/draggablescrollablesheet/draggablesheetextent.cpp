// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9, see draggablesheetextent.h.
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

#include "draggablesheetextent.h"

#include <QtCore/QtNumeric>

#include <cmath>

namespace Material3 {

DraggableSheetExtent::DraggableSheetExtent(QObject *parent) : QObject(parent) { }

QList<qreal> DraggableSheetExtent::impliedSnapSizes(const QList<qreal> &snapSizes, qreal minSize,
                                                    qreal maxSize)
{
    if (snapSizes.isEmpty())
        return { minSize, maxSize };
    QList<qreal> sizes;
    if (snapSizes.first() != minSize)
        sizes.append(minSize);
    sizes.append(snapSizes);
    if (snapSizes.last() != maxSize)
        sizes.append(maxSize);
    return sizes;
}

qreal DraggableSheetExtent::availablePixels(qreal maxSize, qreal roomHeight)
{
    return maxSize * roomHeight;
}

qreal DraggableSheetExtent::pixelsToSize(qreal pixels, qreal availablePixels, qreal maxSize)
{
    if (availablePixels == 0.0)
        return 0.0;
    return pixels / availablePixels * maxSize;
}

qreal DraggableSheetExtent::sizeToPixels(qreal size, qreal availablePixels, qreal maxSize)
{
    if (maxSize == 0.0)
        return 0.0;
    return size / maxSize * availablePixels;
}

qreal DraggableSheetExtent::clampedSize(qreal size, qreal minSize, qreal maxSize)
{
    if (size < minSize)
        return minSize;
    if (size > maxSize)
        return maxSize;
    return size;
}

qreal DraggableSheetExtent::replacedSize(qreal size, bool hasChanged, qreal initialSize,
                                         qreal minSize, qreal maxSize)
{
    return hasChanged ? clampedSize(size, minSize, maxSize) : initialSize;
}

bool DraggableSheetExtent::takesUserOffset(qreal size, qreal minSize, qreal maxSize, qreal delta)
{
    const bool atMin = minSize >= size; // isAtMin, :548
    const bool atMax = maxSize <= size; // isAtMax, :549
    // The source's delta is the pointer's as well: a finger that goes down scrolls a list
    // backward (flutter: widgets/scroll_activity.dart:397-416)
    return !(atMin || atMax) || (atMin && delta < 0.0) || (atMax && delta > 0.0);
}

qreal DraggableSheetExtent::toleranceVelocity(qreal devicePixelRatio)
{
    return 1.0 / (0.050 * devicePixelRatio);
}

qreal DraggableSheetExtent::toleranceDistance(qreal devicePixelRatio)
{
    return 1.0 / devicePixelRatio;
}

qreal DraggableSheetExtent::flingVelocity(qreal velocity, Theme::Platform platform)
{
    // kMinFlingVelocity and kMaxFlingVelocity (flutter: gestures/constants.dart:90, 95)
    qreal minimum = 50.0;
    qreal maximum = 8000.0;
    // BouncingScrollPhysics, on macOS with ScrollDecelerationRate.fast (flutter:
    // widgets/scroll_configuration.dart:230-233, 246-250, widgets/scroll_physics.dart:780,
    // 807-810)
    if (platform == Theme::IOS || platform == Theme::MacOS)
        minimum *= 2.0;
    if (platform == Theme::MacOS)
        maximum *= 8.0;
    if (!(qAbs(velocity) > minimum))
        return 0.0;
    return qBound(-maximum, velocity, maximum);
}

qreal DraggableSheetExtent::currentSnapSize(qreal size, const QList<qreal> &snapSizes,
                                            qreal toleranceSize)
{
    for (const qreal snapSize : snapSizes) {
        if (qAbs(size - snapSize) <= toleranceSize)
            return snapSize;
    }
    return qQNaN();
}

bool DraggableSheetExtent::settlesOnRelease(qreal velocity, bool shouldSnap, bool atMax)
{
    // The third case of the source, a downward velocity while the list is scrolled, is
    // none here: the list is at its top
    return !((velocity == 0.0 && !shouldSnap) || (velocity > 0.0 && atMax));
}

qreal DraggableSheetExtent::snapTarget(qreal position, qreal velocity,
                                       const QList<qreal> &pixelSnapSizes,
                                       qreal toleranceVelocity)
{
    if (pixelSnapSizes.isEmpty())
        return position;
    qsizetype next = 0;
    while (next < pixelSnapSizes.size() && !(pixelSnapSizes.at(next) >= position))
        ++next;
    if (next == 0)
        return pixelSnapSizes.first();
    // The source finds a size here always, the position being within the snap sizes
    if (next == pixelSnapSizes.size())
        return pixelSnapSizes.last();
    const qreal nextSize = pixelSnapSizes.at(next);
    if (nextSize == position)
        return nextSize;
    const qreal previousSize = pixelSnapSizes.at(next - 1);
    if (qAbs(velocity) <= toleranceVelocity)
        return position - previousSize < nextSize - position ? previousSize : nextSize;
    return velocity < 0.0 ? previousSize : nextSize;
}

qreal DraggableSheetExtent::snapVelocity(qreal position, qreal target, qreal velocity,
                                         int snapAnimationDuration)
{
    if (snapAnimationDuration > 0)
        return (target - position) * 1000.0 / snapAnimationDuration;
    // The side of the target and not the sign of the velocity: a slow release may snap
    // against its direction (:1142-1143)
    if (target < position)
        return qMin(-minimumSpeed, velocity);
    return qMax(minimumSpeed, velocity);
}

qreal DraggableSheetExtent::snapPosition(qreal position, qreal target, qreal velocity,
                                         qreal seconds)
{
    const qreal newPosition = position + velocity * seconds;
    if ((velocity >= 0.0 && newPosition > target) || (velocity < 0.0 && newPosition < target))
        return target;
    return newPosition;
}

int DraggableSheetExtent::snapMilliseconds(qreal position, qreal target, qreal velocity)
{
    if (target == position || velocity == 0.0)
        return 0;
    return int(std::ceil(qAbs(target - position) / qAbs(velocity) * 1000.0));
}

} // namespace Material3
