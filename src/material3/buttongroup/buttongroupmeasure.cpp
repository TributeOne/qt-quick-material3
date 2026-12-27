// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0, and from
// Compose Animation Core 1.12.0, see buttongroupmeasure.h.
// Copyright 2024 The Android Open Source Project. Copyright 2019 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).
//
// Short references: BG is compose material3: ButtonGroup.kt.

#include "buttongroupmeasure.h"

#include <algorithm>
#include <cmath>

namespace Material3 {

ButtonGroupMeasure ButtonGroupMeasure::of(const QList<Child> &children, double spacing,
                                          double expandedRatio, double maxWidth,
                                          double overflowWidth)
{
    ButtonGroupMeasure result;
    const qsizetype size = children.size();
    result.widths.resize(size);
    QList<double> &widths = result.widths;

    // the children without a weight (BG:585-608)
    double totalWeight = 0.0;
    double fixedSpace = 0.0;
    int weightChildrenCount = 0;
    double spaceAfterLastNoWeight = 0.0;
    // whether the children with a weight fill what is left of the group exactly
    bool filled = false;
    bool spacingCut = false;
    for (qsizetype i = 0; i < size; ++i) {
        const Child &child = children.at(i);
        if (child.weight > 0.0) {
            totalWeight += child.weight;
            ++weightChildrenCount;
        } else {
            const double remaining = maxWidth - fixedSpace;
            const double desiredWidth = std::max(child.width, 0.0);
            widths[i] = desiredWidth;
            spaceAfterLastNoWeight = std::min(spacing, std::max(remaining - desiredWidth, 0.0));
            spacingCut = spacingCut || spaceAfterLastNoWeight < spacing;
            fixedSpace += desiredWidth + spaceAfterLastNoWeight;
        }
    }
    if (weightChildrenCount == 0) {
        fixedSpace -= spaceAfterLastNoWeight; // BG:611-614
    } else {
        // what is left for the weights: of the width a group has, and nothing of one that
        // has none, whose least width is 0 (BG:617-628)
        const double targetSpace = maxWidth != unbounded ? maxWidth : 0.0;
        const double arrangementSpacingTotal = spacing * (weightChildrenCount - 1);
        const double left = targetSpace - fixedSpace - arrangementSpacingTotal;
        const double remainingToTarget = std::max(left, 0.0);
        const double weightUnitSpace = remainingToTarget / totalWeight;
        // Each its share, and the last one what the others leave: the origin rounds the
        // shares to whole pixels and hands the rest of the rounding to the first children
        // (BG:629-652), so that the shares are together what was to share, to the pixel.
        // Here nothing is rounded to a pixel, but a share is a rounded number too, and the
        // same holds: together they are what was to share.
        double shared = 0.0;
        qsizetype lastWeighted = -1;
        for (qsizetype i = 0; i < size; ++i) {
            if (children.at(i).weight > 0.0) {
                widths[i] = std::max(0.0, weightUnitSpace * children.at(i).weight); // BG:648-650
                shared += widths.at(i);
                lastWeighted = i;
            }
        }
        const double others = shared - widths.at(lastWeighted);
        widths[lastWeighted] = std::max(0.0, remainingToTarget - others);
        filled = maxWidth != unbounded && left >= 0.0 && !spacingCut;
    }

    // what fits (BG:673-716)
    double desiredWidth = spacing * double(std::max<qsizetype>(size - 1, 0));
    for (double width : std::as_const(widths))
        desiredWidth += width;
    // Children with weights that fill the group need its width, by what they were given:
    // that number is the group's width itself, not the sum of the numbers above, whose
    // rounding may lie on either side of it. In the origin's whole pixels the two are one.
    if (filled)
        desiredWidth = maxWidth;
    int lastItem = 0;
    if (desiredWidth <= maxWidth) {
        lastItem = int(size);
        result.space = desiredWidth;
    } else {
        double remainingSpace = maxWidth - overflowWidth;
        result.space = overflowWidth;
        while (lastItem < size && widths.at(lastItem) <= remainingSpace) {
            result.space += widths.at(lastItem);
            result.shownSpace += widths.at(lastItem);
            remainingSpace -= widths.at(lastItem++) + spacing;
        }
        result.space += spacing * lastItem;
        result.shownSpace += spacing * lastItem;
        // what the indicator is measured with (BG:711-713)
        result.overflowRoom = std::max(0.0, remainingSpace + overflowWidth);
    }
    result.shown = lastItem;

    // the pressed children grow and their neighbors give way (BG:718-769)
    if (size > 1) {
        for (qsizetype index = 0; index < lastItem; ++index) {
            const double pressed = children.at(index).pressed;
            if (pressed == 0.0)
                continue;
            double actualGrowth = 0.0;
            if (index >= 1 && index < lastItem - 1) {
                const double targetGrowth = pressed
                        * std::min({ expandedRatio * widths.at(index) / 2.0,
                                     children.at(index - 1).compressionLimit,
                                     children.at(index + 1).compressionLimit });
                const double growthLeft = std::min(targetGrowth, widths.at(index - 1));
                const double growthRight = std::min(targetGrowth, widths.at(index + 1));
                widths[index - 1] -= growthLeft;
                widths[index + 1] -= growthRight;
                actualGrowth = growthLeft + growthRight;
            } else if (index == 0) {
                const double targetGrowth = pressed
                        * std::min(expandedRatio * widths.at(index),
                                   children.at(index + 1).compressionLimit);
                const double growthRight = std::min(targetGrowth, widths.at(index + 1));
                widths[index + 1] -= growthRight;
                actualGrowth = growthRight;
            } else {
                const double targetGrowth = pressed
                        * std::min(expandedRatio * widths.at(index),
                                   children.at(index - 1).compressionLimit);
                const double growthLeft = std::min(targetGrowth, widths.at(index - 1));
                widths[index - 1] -= growthLeft;
                actualGrowth = growthLeft;
            }
            widths[index] += actualGrowth;
        }
    }
    return result;
}

QList<double> ButtonGroupMeasure::positions(double spacing, double groupWidth,
                                            bool mirrored) const
{
    QList<double> result;
    result.reserve(shown);
    double x = 0.0;
    for (int i = 0; i < shown; ++i) {
        result.append(mirrored ? groupWidth - x - widths.at(i) : x);
        x += widths.at(i) + spacing;
    }
    return result;
}

ButtonGroupPress::ButtonGroupPress() : m_value(SpringDescription(), 0.0)
{
    // the origin's animation ends on its target
    m_value.snapToEnd = true;
}

void ButtonGroupPress::setPressed(bool pressed, const SpringDescription &spring)
{
    if (m_pressed == pressed)
        return;
    m_pressed = pressed;
    m_value.spring = spring;
    if (pressed) {
        // Also while it waits to go back, or goes back (BG:1032-1034). The press ends the way
        // back, which runs in what the next press cancels (collectLatest, BG:1032, 1037), and
        // a way that is cancelled leaves the number without a velocity (compose animation
        // core 1.12.0: Animatable.kt:324-326, 354-357): it grows again from rest. While it
        // waits it still grows, in a job of its own that nothing cancels (BG:1034), and goes
        // on with the velocity it has.
        const bool goingBack = !m_waiting && m_value.isRunning();
        m_waiting = false;
        if (goingBack)
            m_value.animateTo(1.0, 0.0);
        else
            m_value.animateTo(1.0);
    } else if (m_value.value() > releaseThreshold) {
        m_value.animateTo(0.0); // BG:1036-1037
    } else {
        m_waiting = true;
        m_waited = 0.0;
    }
}

void ButtonGroupPress::jumpTo(bool pressed)
{
    m_pressed = pressed;
    m_waiting = false;
    m_value.setValue(pressed ? 1.0 : 0.0);
}

void ButtonGroupPress::advance(double milliseconds)
{
    m_value.advance(milliseconds);
    if (!m_waiting)
        return;
    m_waited += milliseconds;
    if (m_value.value() > releaseThreshold || m_waited > longestWait) { // BG:1287-1294
        m_waiting = false;
        m_value.animateTo(0.0);
    }
}

} // namespace Material3
