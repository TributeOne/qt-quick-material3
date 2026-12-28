// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library and from the Flutter framework, see
// mergeablematerial.h.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

#include "mergeablematerial.h"

#include "color/colormath.h"

#include <algorithm>

namespace Material3 {

void MergeableMaterial::update(const QList<bool> &gapAfter, qsizetype slices,
                               const QColor &dividerColor, bool atOnce)
{
    const qsizetype before = m_slices.size();
    m_slices.resize(slices);
    m_gaps.resize(std::max<qsizetype>(0, slices - 1));
    for (qsizetype i = 0; i < m_gaps.size(); ++i)
        updateGap(m_gaps[i], gapAfter.value(i), atOnce);

    for (qsizetype i = 0; i < slices; ++i) {
        Slice &slice = m_slices[i];
        // MM:554-574
        const bool divided[2] = { i > 0 && isDividedAt(i - 1),
                                  i < slices - 1 && isDividedAt(i) };
        const bool same = slice.divided[0] == divided[0] && slice.divided[1] == divided[1]
                && ((!divided[0] && !divided[1]) || slice.color == dividerColor);
        const bool shown = !atOnce && i < before;
        if (same && shown)
            continue;
        for (int s = 0; s < 2; ++s) {
            slice.from[s] = side(i, s);
            slice.to[s] = divided[s] ? Divider { dividerWidth, dividerColor } : Divider();
            slice.divided[s] = divided[s];
        }
        slice.color = dividerColor;
        if (shown)
            slice.way.begin(duration);
        else
            slice.way.finish();
    }
}

void MergeableMaterial::updateGap(Gap &gap, bool wanted, bool atOnce)
{
    AnimationController &controller = gap.controller;
    if (atOnce) {
        gap.present = wanted;
        controller.setValue(wanted ? 1.0 : 0.0);
    } else if (wanted && !gap.present) {
        gap.present = true; // MM:391-399
        controller.setValue(0.0);
        controller.run(true);
    } else if (wanted && controller.status == AnimationController::Reverse) {
        controller.run(true); // MM:356-357
    } else if (!wanted && gap.present && controller.status != AnimationController::Reverse) {
        controller.run(false); // MM:428-433
    }
    // MM:270-277
    if (controller.status == AnimationController::Dismissed)
        gap.present = false;
}

void MergeableMaterial::advance(double milliseconds)
{
    for (Gap &gap : m_gaps)
        gap.controller.advance(milliseconds);
    for (Slice &slice : m_slices)
        slice.way.advance(milliseconds);
}

bool MergeableMaterial::isRunning() const
{
    return std::any_of(m_gaps.cbegin(), m_gaps.cend(),
                       [](const Gap &gap) { return gap.controller.running; })
            || std::any_of(m_slices.cbegin(), m_slices.cend(),
                           [](const Slice &slice) { return slice.way.isRunning(); });
}

// _willNeedDivider (MM:521-529): while a gap closes, its two slices have their dividers already
bool MergeableMaterial::isDividedAt(qsizetype place) const
{
    const Gap &gap = m_gaps.at(place);
    return !gap.present || gap.controller.status == AnimationController::Reverse;
}

bool MergeableMaterial::hasGap(qsizetype after) const
{
    return after >= 0 && after < m_gaps.size() && m_gaps.at(after).present;
}

// CurvedAnimation without a curve for the way back (MM:190-192)
double MergeableMaterial::gapShare(qsizetype after) const
{
    return hasGap(after) ? Easings::legacy.transform(m_gaps.at(after).controller.value) : 0.0;
}

// _borderRadius (MM:468-509): the two outer edges always have their corners
double MergeableMaterial::topRadius(qsizetype slice) const
{
    return slice == 0 ? cornerRadius : cornerRadius * gapShare(slice - 1);
}

double MergeableMaterial::bottomRadius(qsizetype slice) const
{
    return slice == m_slices.size() - 1 ? cornerRadius : cornerRadius * gapShare(slice);
}

MergeableMaterial::Divider MergeableMaterial::side(qsizetype slice, int index) const
{
    const Slice &shown = m_slices.at(slice);
    const Divider &from = shown.from[index];
    const Divider &to = shown.to[index];
    if (!shown.way.isRunning())
        return to;
    const double share = shown.way.share();
    return { from.width + (to.width - from.width) * share, mixColors(from.color, to.color, share) };
}

} // namespace Material3
